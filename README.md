# STM32 Smart Air Mouse & Spatial Controller

A wired/wireless spatial controller (gyroscopic air mouse) implemented in **pure C** on an **ARM Cortex-M4 (STM32F411)** microcontroller. Designed to eliminate ergonomic and precision flaws of traditional air mice in desktop computing environments.

Developed as an interdisciplinary project bridging Product Design (**Design Laboratory**) and Embedded Systems (**Microprocessor Engineering II**) at AGH University of Krakow.

---

## Project Overview & Problem Statement

Traditional in-air mice suffer from a major ergonomic defect known as **Click-Jitter**: the physical force applied to press a button inadvertently tilts the hand, causing the cursor to slip away from small desktop GUI targets (such as window close buttons or checkboxes).

This project modernizes the air mouse concept by introducing:

1. **Anti-Jitter Click Stabilization (Core Innovation):** A software algorithm that locks/stabilizes cursor coordinates for **120 ms** during switch actuation to ensure pinpoint click accuracy (automatically resuming for Drag & Drop).
2. **Clutch / Freeze Control:** An integrated momentary clutch allowing the user to reposition their arm without displacing the cursor.
3. **Pure C Embedded Architecture:** Developed completely from scratch without high-level abstraction frameworks (no Arduino), utilizing STM32 HAL, hardware timers, EXTI interrupts, and native USB Device HID middleware.

---

## Key Features

- **6-Axis Motion Tracking:** Reads angular velocity and acceleration from the **Bosch GY-BMI160** sensor via I2C at 100 Hz.
- **Native USB HID Emulation:** Uses the STM32 on-chip Full-Speed USB controller to emulate a hardware mouse. Plug & Play on Windows, macOS, and Linux (no drivers required).
- **Wireless BLE Support:** Integrates an **HM-10** Bluetooth Low Energy module over UART for battery-powered operation.
- **Dynamic Speed Scaling (Acceleration):** Non-linear mapping—slow gestures provide pixel-level precision, while quick flicks enable rapid multi-monitor traversal.
- **In-Air Scroll Mode:** Holding the secondary function switch converts pitch inclination into vertical mouse-wheel scrolling.
- **Deadzone Noise Filtering:** Rejects natural physiological tremors when holding the device stationary.

---

## Hardware Specification (Bill of Materials)

| Component | Model / Spec | Role |
| :--- | :--- | :--- |
| **Microcontroller** | **STM32F411CEU6** ("Black Pill") | ARM Cortex-M4 @ 100 MHz, Hardware USB OTG FS |
| **Debugger / Programmer** | **ST-Link V2** (SWD) | Hardware flashing and real-time register debugging |
| **IMU Sensor** | **Bosch GY-BMI160** | 3-axis gyroscope + 3-axis accelerometer (I2C) |
| **Bluetooth Module** | **HM-10 BLE 4.0** | Wireless UART-to-BLE communication |
| **Switches & Debounce** | **3x Tactile Switches** + RC (`10k` / `100nF`) | Left Click, Right Click, Clutch/Scroll |
| **Power Subsystem** | **Li-Po 3.7V 2000mAh** + **TP4056** + **MT3608** + `1N5819` | USB-C charging, 5V step-up regulation, reverse-current protection |
| **Enclosure** | Custom 3D-printed PETG/PLA | Ergonomic handheld chassis |

---

## Hardware Pinout & Wiring (Matches KiCAD Schematic)

| Peripheral | Sensor / Module Pin | STM32 Pin | Function / Configuration |
| :--- | :--- | :--- | :--- |
| **GY-BMI160 (IMU)** | `VCC` / `CS` | **3.3V** | Power supply & I2C mode select (`CS=HIGH`) |
| **GY-BMI160 (IMU)** | `GND` / `SDO` | **GND** | Ground reference & I2C address (`0x68`) |
| **GY-BMI160 (IMU)** | `SCL` | **PB6** | `I2C1_SCL` (400 kHz, external `4.7k` pull-up) |
| **GY-BMI160 (IMU)** | `SDA` | **PB7** | `I2C1_SDA` (400 kHz, external `4.7k` pull-up) |
| **GY-BMI160 (IMU)** | `INT1` | **PB5** | Hardware Data-Ready interrupt |
| **HM-10 (BLE)** | `VCC` / `GND` | **5V** / **GND** | Module power supply |
| **HM-10 (BLE)** | `RXD` / `TXD` | **PA9** / **PA10** | `USART1_TX` / `USART1_RX` |
| **HM-10 (BLE)** | `STATE` | **PB0** | BLE connection status monitoring |
| **Left Click (LMB)** | Pin 1 / Pin 2 | **PA1** / **GND** | `GPIO_EXTI1` (`INPUT_PULLUP` + `100nF` RC) |
| **Right Click (RMB)** | Pin 1 / Pin 2 | **PA2** / **GND** | `GPIO_EXTI2` (`INPUT_PULLUP` + `100nF` RC) |
| **Clutch / Function** | Pin 1 / Pin 2 | **PA3** / **GND** | `GPIO_EXTI3` (`INPUT_PULLUP` + `100nF` RC) |
| **PC Host Link** | Type-C Receptacle | **PA11 / PA12** | Native `USB_OTG_FS` (`DM` / `DP`) |
| **SWD Debug Header** | `SWCLK` / `SWDIO` | **PA14 / PA13** | ST-Link V2 programming interface |

---

## System Architecture

```mermaid
graph LR
    A["Sensors & Inputs<br/>• GY-BMI160 (IMU)<br/>• 3x Tact Switches (RC)"] -->|I2C / EXTI| B["STM32F411 (Pure C)<br/>• Anti-Jitter Lock (120ms)<br/>• Deadzone & Scaling"]
    B -->|USB OTG FS HID| C["Host PC (Wired)"]
    B -->|USART1 -> HM-10| D["Host PC (Wireless BLE)"]
```
## Software Architecture

- **Language:** Pure C (C99 standard)
- **IDE / Toolchain:** STM32CubeIDE & GNU Arm Embedded Toolchain
- **Hardware Abstraction:** STM32Cube HAL / CMSIS
- **USB Stack:** STM32 USB Device Middleware (Class: Human Interface Device / HID Mouse)

---

## Milestones & Roadmap

- [x] **Stage I:** Project scope definition, competitor benchmark, SMART requirements & TM2/Design Lab split.
- [x] **Stage II (Hardware Selection):** Finalized BOM (`STM32F411`, `GY-BMI160`, `HM-10`, `TP4056`, `MT3608`, `Li-Po 2000mAh`).
- [x] **Stage II (Architecture & Schematics):** Block diagram, DFD Level 1, 100 Hz Flowchart, and complete **KiCAD** electrical schematic.
- [x] **Stage III (Initial Bring-up):** Breadboard assembly and working STM32CubeIDE USB HID Mouse cursor prototype.
- [ ] **Stage III (Core Firmware):** Full `GY-BMI160` gyroscope driver, `TIM2` 100 Hz sampling, 120 ms Anti-Jitter Lock, Clutch/Scroll, and `HM-10` UART bridge.
- [ ] **Stage III (Enclosure):** CAD modeling & 3D printing of the ergonomic handheld chassis + final battery integration.
- [ ] **Stage IV (Validation & Delivery):** Click-precision testing (120 ms lock), multi-OS validation, and final project report.

---

## Authors
- **Przemysław Jasiński** – Hardware selection, KiCAD schematics, IMU driver & prototyping
- **Bartłomiej Ślusarz** – System architecture, USB HID / BLE stack, CAD enclosure & core algorithms
