#include "PlcInterface.h"

#include <SPI.h>
#include <Ethernet.h>
#include <ArduinoModbus.h>

#include "SerialCommand.h"

// ===================== DEBUG =====================
#define PLC_DEBUG 1
#if PLC_DEBUG
#define DBG(x)   Serial.print(x)
#define DBGLN(x) Serial.println(x)
#else
#define DBG(x)
#define DBGLN(x)
#endif

// ===================== RÉSEAU =====================
static byte MAC_ADDR[] = { 0xA8, 0x61, 0x0A, 0xAE, 0x7A, 0x08 };

static IPAddress ARDUINO_IP(84, 37, 139, 10);
static IPAddress PLC_IP(84, 37, 139, 248);
static const uint16_t PLC_PORT = 502;


static IPAddress SUBNET(255, 0, 0, 0);
static IPAddress GATEWAY(84, 0, 0, 1);
static IPAddress DNS(84, 0, 0, 1);

// ===================== MODBUS =====================
static EthernetClient ethClient;
static ModbusTCPClient modbusClient(ethClient);
static bool plcConnected = false;

// ===================== ÉTAT =====================
static int8_t trackState = -1;     // -1 = inconnu, 0 = voie OFF, 1 = voie ON
static bool   aruLatched = false;  // true depuis un ARU, jusqu'à ce que l'automate remette la vitesse à 0
static long   lastCab = -1, lastSpeed = -1, lastFlags = -1;   // dernière consigne envoyée au train 1

// cadence
static uint32_t lastPollMs = 0;
static const uint32_t POLL_PERIOD_MS = 100;
static uint32_t lastStatusMs = 0;
static uint32_t bootMs = 0;
static const uint32_t POWER_GUARD_MS = 3000;
// ===================== LIMITE DE VITESSE =====================
// Vitesse max envoyee au train (0..126), quelle que soit la consigne de l'automate
#define MAX_SPEED 126

// ===================== DEMARRAGE AUTOMATIQUE =====================
// 0 = mode manuel : l'automate ne met pas la voie sous tension et ne lance pas le train.
//     Tout se commande au moniteur serie (<1>, <t ...>). Seul l'arret d'urgence automate coupe la voie.
// 1 = l'automate commande la voie et le train 1 (comportement d'origine)
#define PLC_AUTO_START 1

// ===================== MAPPING %MW =====================
static const int MW_ARU = 21;  // %MW21
static const int MW_POWER = 20;  // %MW20

// Loco[1] block mapping: %MW210..216
static const int BASE_T1 = 210;
enum {
    OFS_CAB = 0,
    OFS_SPEED = 1,
    OFS_FLAGS = 2,
    OFS_FMASK1 = 3,
    OFS_FMASK2 = 4,
    OFS_SEQ = 5,
    OFS_ACK = 6
};

// ===================== HELPERS =====================
static void dccParseNoBrackets(const char* cmdNoBrackets) {
    // DCC++ BaseStation parse sans < >
    char buf[MAX_COMMAND_LENGTH + 1];
    strncpy(buf, cmdNoBrackets, MAX_COMMAND_LENGTH);
    buf[MAX_COMMAND_LENGTH] = '\0';
    SerialCommand::parse(buf);
}

static void ensureConnected() {
    if (plcConnected && modbusClient.connected()) return;

    if (plcConnected && !modbusClient.connected()) {
        plcConnected = false;
        DBGLN("[PLC] TCP lost");
    }

    DBG("[PLC] Connect ... ");
    if (modbusClient.begin(PLC_IP, PLC_PORT)) {
        plcConnected = true;
        DBGLN("OK");
    }
    else {
        plcConnected = false;
        DBGLN("FAIL");
    }
}

static void applyTrackPower(uint16_t aru, uint16_t power) {
    // ARU prioritaire: voie OFF
    if (aru != 0) {
        // Echo debug: what we send to DCC++
        DBGLN("[DCC] CMD <0>");
        dccParseNoBrackets("0");   // Track power OFF
        return;
    }

    if (power != 0) {
        DBGLN("[DCC] CMD <1>");
        dccParseNoBrackets("1");  // Track power ON
    } else {
        DBGLN("[DCC] CMD <0>");
        dccParseNoBrackets("0");  // Track power OFF
    }
}

static bool writeAckT1(uint16_t ackValue) {
    return modbusClient.holdingRegisterWrite(BASE_T1 + OFS_ACK, ackValue);
}

static void applyTrain1Throttle(uint16_t cab, int16_t speed, uint16_t flags) {
    // Convention: DIR is bit0 of Flags (1=avant, 0=arriere). Speed is 0..126.
    uint8_t dir = (flags & 0x0001) ? 1 : 0;

    int spd = (int)speed;
    if (spd < 0) spd = 0;
    if (spd > 126) spd = 126;
    if (spd > MAX_SPEED) spd = MAX_SPEED;   // speed cap (see MAX_SPEED at top of file)

    // DCC++ command from the controller side: <t 1 CAB SPEED DIR>
    // Internally, SerialCommand::parse() expects the content without '<' '>'
    char cmd[40];
    snprintf(cmd, sizeof(cmd), "t 1 %u %d %u", (unsigned)cab, spd, dir);

    // Echo the exact frame format you expect to see
    Serial.print("[DCC] CMD <");
    Serial.print(cmd);
    Serial.println(">");

    dccParseNoBrackets(cmd);
}

// Envoie <0>/<1> uniquement quand l'état de la voie change
static void setTrack(uint8_t on) {
    if (trackState == on) return;
    DBG("[DCC] CMD <"); DBG(on ? "1" : "0"); DBGLN(">");
    dccParseNoBrackets(on ? "1" : "0");
    trackState = on;
}

// Charge un arrêt d'urgence dans le registre 1 : il reste actif au retour du courant
static void estopTrain1() {
    if (lastCab < 1) return;                 // aucun train connu -> rien à arrêter
    char cmd[32];
    snprintf(cmd, sizeof(cmd), "t 1 %ld -1 %d", lastCab, (lastFlags & 1) ? 1 : 0);
    Serial.print("[DCC] CMD <"); Serial.print(cmd); Serial.println(">");
    dccParseNoBrackets(cmd);
    lastSpeed = -1;                          // force le renvoi de la prochaine consigne
}

// ===================== API =====================
void plcInit() {
    // Désactive la SD si elle existe (souvent CS=4)
    pinMode(4, OUTPUT);
    digitalWrite(4, HIGH);

    // Init Ethernet (W5100/W5500 souvent CS=10)
    Ethernet.init(10);
    Ethernet.begin(MAC_ADDR, ARDUINO_IP, DNS, GATEWAY, SUBNET);
    delay(1000);

    DBGLN("=== PLC INIT ===");
    DBG("IP Arduino: ");
    DBGLN(Ethernet.localIP());
    bootMs = millis();
    plcConnected = false;
    lastPollMs = 0;
    lastStatusMs = 0;

    // connexion initiale
    ensureConnected();

}

void plcPoll() {
    ensureConnected();
    if (!plcConnected) return;

    long aru   = modbusClient.holdingRegisterRead(MW_ARU);
    long power = modbusClient.holdingRegisterRead(MW_POWER);

    if (aru < 0 || power < 0) {
        DBGLN("[PLC] MW20/21 read fail -> disconnect");
        plcConnected = false;
        return;
    }

    // ── Anti-spam : on ne logue que si aru ou power changent ──
    static long lastAruLog = -1;
    static long lastPowerLog = -1;
    if (aru != lastAruLog || power != lastPowerLog) {
        Serial.print("Power="); Serial.print(power);
        Serial.print(" ARU=");  Serial.println(aru);
        lastAruLog = aru;
        lastPowerLog = power;
    }

#if !PLC_AUTO_START
    // Mode manuel : rien ne demarre tout seul ; seul l'ARU de l'automate coupe la voie
    if (aru != 0) {
        if (!aruLatched) {
            DBGLN("[PLC] ARU actif -> track OFF");
            dccParseNoBrackets("0");
            trackState = 0;
            aruLatched = true;
        }
    } else {
        aruLatched = false;
    }
    return;
#endif

    // ---- 1) ARU prioritaire : e-stop du train + voie OFF ----
    if (aru != 0) {
        if (!aruLatched) {
            DBGLN("[PLC] ARU actif -> e-stop + track OFF");
            estopTrain1();
            aruLatched = true;
        }
        setTrack(0);
        return;
    }

    // ---- 2) Alimentation voie ----
    if (power == 0) {
        setTrack(0);
        return;
    }
    setTrack(1);

    // ---- 3) Train 1 ----
    long cab_i = modbusClient.holdingRegisterRead(BASE_T1 + OFS_CAB);
    long spd_i = modbusClient.holdingRegisterRead(BASE_T1 + OFS_SPEED);
    long flg_i = modbusClient.holdingRegisterRead(BASE_T1 + OFS_FLAGS);

    if (cab_i < 0 || spd_i < 0 || flg_i < 0) {
        DBGLN("[PLC] Train1 block read fail");
        plcConnected = false;
        return;
    }

    // Réarmement : après un ARU, rien ne repart tant que l'automate n'a pas remis la vitesse à 0
    if (aruLatched) {
        if ((int16_t)spd_i > 0) return;
        aruLatched = false;
        DBGLN("[PLC] Rearmement OK");
    }

    // On renvoie si CAB, vitesse OU sens a changé
    if (cab_i == lastCab && spd_i == lastSpeed && flg_i == lastFlags) return;

    applyTrain1Throttle((uint16_t)cab_i, (int16_t)spd_i, (uint16_t)flg_i);
    lastCab = cab_i;
    lastSpeed = spd_i;
    lastFlags = flg_i;
}