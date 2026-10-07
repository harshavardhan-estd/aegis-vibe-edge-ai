# AegisVibe Hardware Wiring & Interface Specification

This document details the physical pin connections, schematic considerations, and Bill of Materials (BOM) for deploying the AegisVibe Predictive Maintenance Node on physical hardware or the Wokwi emulator.

---

## 1. GPIO Pinout Mapping (ESP32 DevKit v1)

| Peripheral / Component | Pin Name | ESP32 GPIO | Pin Mode | Description |
| :--- | :--- | :--- | :--- | :--- |
| **MPU6050 / Accel** | `SDA` | **GPIO 21** | I2C Data | 400 kHz Fast-Mode I2C Bus |
| **MPU6050 / Accel** | `SCL` | **GPIO 22** | I2C Clock | 400 kHz Fast-Mode I2C Bus |
| **MPU6050 / Accel** | `VCC` | `3V3` | Power | 3.3V Regulated Rail |
| **MPU6050 / Accel** | `GND` | `GND` | Ground | System Common Ground |
| **SSD1306 OLED** | `SDA` | **GPIO 21** | I2C Data | Shared I2C Bus (Addr: `0x3C`) |
| **SSD1306 OLED** | `SCL` | **GPIO 22** | I2C Clock | Shared I2C Bus (Addr: `0x3C`) |
| **Green LED (Normal)** | Anode | **GPIO 2** | Output | ISO Zone A/B Normal Operation |
| **Yellow LED (Warning)** | Anode | **GPIO 4** | Output | ISO Zone C Maintenance Alert |
| **Red LED (Critical)** | Anode | **GPIO 15** | Output | ISO Zone D Emergency Trip |
| **Fault Inject Button** | Terminal 1 | **GPIO 18** | Input Pullup | Cycles synthetic fault injections |
| **Calibrate Button** | Terminal 1 | **GPIO 19** | Input Pullup | Re-triggers baseline learning |

---

## 2. Schematic Wiring Diagram (ASCII)

```
        +-----------------------------------+
        |       ESP32 DevKit v1 MCU         |
        |                                   |
        |   [GPIO 21] ----+---------------+ |
        |                 |               | |
        |   [GPIO 22] --+ |               | |
        |               | |               | |
        |   [GPIO 2 ] --|-|--[330R]--[>| (Green LED) --- GND
        |   [GPIO 4 ] --|-|--[330R]--[>| (Yellow LED) -- GND
        |   [GPIO 15] --|-|--[330R]--[>| (Red LED) ----- GND
        |                                   |
        |   [GPIO 18] ----[Pushbutton]------------------ GND
        |   [GPIO 19] ----[Pushbutton]------------------ GND
        |                                   |
        |   [3.3V] -------+---------------+ |
        |   [GND] --------+---------------+ |
        +-----------------|---------------|-+
                          |               |
               +----------+----+   +------+--------+
               |  MPU6050      |   | SSD1306 OLED  |
               |  I2C: 0x68    |   | I2C: 0x3C     |
               |  VCC, GND     |   | VCC, GND      |
               |  SCL, SDA     |   | SCL, SDA      |
               +---------------+   +---------------+
```

---

## 3. Bill of Materials (BOM)

| Item | Component Description | Quantity | Est. Unit Cost (USD) |
| :--- | :--- | :--- | :--- |
| 1 | ESP32-WROOM-32D / DevKit V1 Board | 1 | $4.50 |
| 2 | MPU6050 6-DoF I2C Accelerometer Module | 1 | $1.80 |
| 3 | 0.96" 128x64 I2C OLED Display (SSD1306) | 1 | $3.20 |
| 4 | 5mm Diffused LEDs (1x Green, 1x Yellow, 1x Red) | 3 | $0.30 |
| 5 | 330 $\Omega$ 1/4W Current Limiting Resistors | 3 | $0.15 |
| 6 | Tactile Push Buttons (6x6mm) | 2 | $0.20 |
| 7 | Breadboard & Jumper Wire Assortment | 1 | $2.50 |
| **Total** | | | **~$12.65** |
