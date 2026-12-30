# Industrial Railway PLC Integration

I adapted the Arduino firmware for the CRESIEA × INRAD railway demonstrator so an industrial PLC could control a model locomotive over Modbus TCP.

My main contribution was [PlcInterface.cpp](PlcInterface.cpp). It reads the PLC’s holding registers and translates them into commands for the existing DCC++ command station. DCC++ handles the packets sent to the track.

## What happens after an emergency stop?

Suppose the locomotive is running at speed step 40. The operator presses the emergency stop, but the PLC still holds 40 in its speed register. If the Arduino accepts that value as soon as the stop clears, the locomotive could restart without a new command.

I added a latch in automatic mode to handle that case. When the Arduino reads an emergency stop, it sends a stop command to the last known locomotive, if available, and switches off track power.

**Restoring track power and accepting a speed command are separate decisions.** Once the stop clears, the PLC can request track power again. The latch stays set while the speed request is positive. For a valid speed step (0–126), the PLC must send zero to clear it.

| PLC speed step | Emergency stop | Expected response with power requested |
|---:|---|---|
| 40 | Clear | Send the speed command |
| 40 | Active | Stop the known locomotive and cut track power |
| 40 | Cleared | Restore track power but block the old speed command |
| 0 | Clear | Clear the latch and accept zero speed |
| 25 | Clear | Accept the new speed command |

## From PLC registers to DCC++

```mermaid
flowchart TD
    A[PLC holding registers] -->|Modbus TCP| B[Arduino PLC interface]
    B -->|Power and throttle commands| C[DCC++ command station]
    C --> D[Railway track]
```

The interface reads these registers for the first locomotive in automatic mode.

| Register | Meaning |
|---|---|
| `%MW20` | Track power request, zero for off |
| `%MW21` | Emergency stop, active when nonzero |
| `%MW210` | Locomotive address |
| `%MW211` | Speed step, limited to 0–126 |
| `%MW212` | Direction in bit 0, 1 for forward and 0 for reverse |

For example, address 3, speed step 40 and forward direction produce the serial log entry `[DCC] CMD <t 1 3 40 1>`. The interface skips repeated throttle commands when the address, speed and flags are unchanged.

## Setup and diagnostics

The demonstrator uses an Arduino Uno, Ethernet shield, motor shield and DCC track. The firmware uses the Arduino AVR core, ArduinoModbus, Ethernet, SPI and EEPROM. Reproducing the full setup also requires the matching PLC configuration.

- [PlcInterface.cpp](PlcInterface.cpp) contains the network settings, register map and `PLC_AUTO_START` switch. The default (`1`) enables PLC control. In manual mode (`0`), serial commands control the train and the PLC emergency stop can still cut track power.
- [DCCpp_Uno.ino](DCCpp_Uno.ino) initializes the system, polls the PLC and logs reset and track-power events.
- [Config.h](Config.h) selects the motor shield and DCC++ communication settings.
- [PacketRegister.cpp](PacketRegister.cpp) and [CurrentMonitor.cpp](CurrentMonitor.cpp) contain the existing packet and track-current handling.

### Communication loss

The firmware retries the connection after a failed register read. That failure alone does not trigger an emergency stop. This academic demonstrator has no certified safety function. The repository covers the Arduino firmware only.

## Related project

I explored a similar recovery question in [DriveGuard](https://github.com/Anisbk00/DriveGuard). Its C++17 controller keeps a simulated motor drive faulted after the current returns to normal and requires separate reset and start commands.
