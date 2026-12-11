# Industrial Railway PLC Integration

## Overview

An industrial railway demonstrator developed within the CRESIEA × INRAD project, integrating an industrial programmable logic controller (PLC) with an Arduino-based Digital Command Control (DCC) system.

The project focuses on embedded C++ development, industrial communication, railway control logic and hardware-software integration.

## Features

- PLC communication through Modbus TCP.
- PLC register acquisition and interpretation.
- Translation of PLC instructions into DCC commands.
- Locomotive speed and direction control.
- Configurable maximum speed.
- Manual and automatic operating modes.
- Emergency-stop handling and restart conditions.
- TCP connection recovery.
- Track power monitoring.
- Microcontroller reset diagnostics.
- Event-driven diagnostic logging.

## Technologies

| Category | Technologies |
|---|---|
| Programming language | C++ |
| Platform | Arduino AVR |
| Industrial control | PLC |
| Industrial protocol | Modbus TCP |
| Network communication | Ethernet, TCP/IP, SPI |
| Railway control | DCC |
| Development environment | Arduino IDE |

## System Architecture

```text
Industrial PLC
      |
      | Modbus TCP
      |
Arduino Ethernet Interface
      |
PLC Communication Module
      |
Command Processing and Control Logic
      |
DCC Base Station
      |
Motor Shield
      |
Railway Demonstrator
```

## Main Components

| File | Responsibility |
|---|---|
| `PlcInterface.cpp` | Modbus TCP communication and PLC command processing |
| `PlcInterface.h` | PLC interface declarations |
| `DCCpp_Uno.ino` | Main firmware loop, initialization and diagnostics |
| `SerialCommand.cpp` | DCC command parsing |
| `PacketRegister.cpp` | DCC packet management |
| `CurrentMonitor.cpp` | Track current monitoring |
| `Config.h` | Hardware and communication configuration |

## Project Contributions

- Adaptation and extension of the existing embedded C++ firmware.
- Integration of PLC communication through Modbus TCP.
- Configuration of manual and automatic operating modes.
- Implementation of configurable locomotive speed limits.
- Adaptation of emergency-stop handling.
- Addition of reset-cause and track-power diagnostics.
- Firmware debugging and hardware-software integration.

## Dependencies

- Arduino AVR Core
- ArduinoModbus
- Arduino Ethernet Library
- SPI
- EEPROM

## Technical Challenges

- Establishing communication between an industrial PLC and an embedded controller.
- Converting industrial register values into railway control commands.
- Managing emergency-stop states and restart conditions.
- Diagnosing power interruptions and microcontroller resets.
- Extending an existing C++ firmware architecture.

## Project Status

Academic engineering demonstrator. The control logic is intended for demonstration purposes and is not a certified industrial safety system.

## Acknowledgements

Based on the DCC++ BaseStation project originally developed by Gregg E. Berman. Upstream code remains subject to its original licensing terms.

## Author

**Anis BEN KHALIFA**

Engineering Student — Embedded Systems
