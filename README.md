# Industrial Railway PLC Integration

This repository contains my firmware adaptation for the CRESIEA × INRAD railway demonstrator.

My work focused on establishing communication between an industrial PLC and an Arduino-based DCC command station using Modbus TCP.

The objective was to allow the PLC to control a locomotive through its holding registers while handling operating modes, track power, emergency stops and communication interruptions.

## How it works

```mermaid
flowchart TD
    A[Industrial PLC] -->|Modbus TCP| B[Arduino Ethernet]
    B --> C[PLC Interface]
    C --> D[DCC Command Station]
    D --> E[Railway Track]
```

I developed the PLC communication interface in C++ to read register values and translate them into commands understood by the existing DCC++ firmware.

The interface manages locomotive speed, direction and track power, while avoiding unnecessary command transmissions when the PLC setpoints remain unchanged.

## Emergency stop and restart behaviour

One of the more interesting problems was deciding what should happen after an emergency stop.

If the locomotive was running before the interruption, the PLC could still contain its previous speed command when the emergency stop was released.

Simply restoring normal operation could therefore cause an unexpected restart.

To address this, I implemented a latched emergency-stop mechanism in automatic mode.

When an emergency stop is activated:

1. An emergency-stop command is issued to the known locomotive.
2. Track power is disconnected.
3. The previous operating condition is invalidated.
4. New positive speed commands are blocked until the PLC returns its speed setpoint to zero.

This allows the system to distinguish between clearing an emergency condition and requesting the locomotive to start again.

## Communication and diagnostics

I also worked on improving the behaviour of the firmware during communication failures and unexpected interruptions.

The implementation includes:

- Modbus TCP connection management and automatic reconnection.
- PLC register reading and command translation.
- Manual and automatic operating modes.
- Locomotive speed limitation.
- Emergency-stop priority and restart conditions.
- Reset-cause and track-power diagnostics.
- Serial logging for troubleshooting.

## Exploring the code

| File | Description |
|---|---|
| [PlcInterface.cpp](PlcInterface.cpp) | Modbus communication, command processing and restart logic |
| [DCCpp_Uno.ino](DCCpp_Uno.ino) | Initialization, main execution loop and diagnostics |
| [Config.h](Config.h) | Hardware and communication configuration |
| [PacketRegister.cpp](PacketRegister.cpp) | Existing DCC packet generation and handling |
| [CurrentMonitor.cpp](CurrentMonitor.cpp) | Track current monitoring |

My main contribution is the PLC integration and adaptation of the existing firmware to the requirements of the railway demonstrator.

## Hardware and dependencies

- Arduino Uno
- Ethernet shield
- Motor shield
- Industrial PLC
- DCC railway demonstrator

The firmware uses the Arduino AVR core with ArduinoModbus, Ethernet, SPI and EEPROM libraries.

Testing the complete system requires the corresponding hardware, PLC configuration and railway demonstrator.

## Related project

The work on emergency-stop handling and restart conditions encouraged me to explore drive control and fault recovery in greater depth.

I independently developed [DriveGuard](https://github.com/Anisbk00/DriveGuard), a C++17 motor drive simulation and validation framework featuring state-machine control, fault diagnostics, performance benchmarking and automated regression testing.

---

This repository contains the Arduino firmware portion of the demonstrator. The PLC and SCADA projects are maintained separately.

The emergency-stop implementation is part of an academic demonstrator and is not a certified industrial safety function.
