# Industrial railway PLC integration

Firmware adaptation for the CRESIEA × INRAD railway demonstrator. An industrial PLC communicates with an Arduino-based DCC command station over Modbus TCP.

My work focused on integrating the PLC into the existing DCC++-based C++ firmware, adding control logic and debugging the hardware/software interface. The underlying DCC command station is existing firmware, not a ground-up implementation.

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
