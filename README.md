

> **Related C++ project — [DriveGuard](https://github.com/Anisbk00/DriveGuard)**
>
> Building on my experience with industrial control systems, I developed DriveGuard, a C++17 simulator for industrial motor drives. It replays telemetry from CSV files to test how a drive responds to faults such as overcurrent and overheating. The project uses CMake and GoogleTest for automated unit and regression testing.


# Industrial railway PLC integration

Firmware adaptation for the CRESIEA × INRAD railway demonstrator. An industrial PLC communicates with an Arduino-based DCC command station over Modbus TCP.

## Control path

```text
PLC -> Modbus TCP -> Arduino Ethernet -> PLC interface
                                        |
                                        v
                                  DCC command station -> track
```

The PLC interface translates register values into locomotive speed, direction and operating-mode commands. It also handles emergency-stop states, restart conditions and network reconnection. Reset-cause and track-power diagnostics help investigate unexpected stops.

## Where to start

- [PlcInterface.cpp](PlcInterface.cpp) — communication and command processing.
- [DCCpp_Uno.ino](DCCpp_Uno.ino) — main loop, initialization and event diagnostics.
- [Config.h](Config.h) — board and communication configuration.
- [PacketRegister.cpp](PacketRegister.cpp) — existing DCC packet handling.
- [CurrentMonitor.cpp](CurrentMonitor.cpp) — track current monitoring.

## Build notes

The firmware uses the Arduino AVR core, ArduinoModbus, Ethernet, SPI and EEPROM libraries. Building and testing the complete system requires the matching Arduino hardware, motor shield, PLC configuration and railway demonstrator.

This repository contains the Arduino firmware, not the complete PLC or SCADA project. The emergency-stop logic is part of an academic demonstrator and is not a certified industrial safety function.
