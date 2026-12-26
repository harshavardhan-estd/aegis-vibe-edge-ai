# AegisVibe: Industrial Edge-AI Vibration & Predictive Maintenance Node

[![CI Verification](https://github.com/harshavardhan-estd/aegis-vibe-edge-ai/actions/workflows/ci.yml/badge.svg)](https://github.com/harshavardhan-estd/aegis-vibe-edge-ai/actions)
[![License: Apache-2.0](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](LICENSE)
[![Platform: ESP32](https://img.shields.io/badge/Platform-ESP32%20Dual--Core-red.svg)](https://www.espressif.com/)
[![RTOS: FreeRTOS](https://img.shields.io/badge/RTOS-FreeRTOS-green.svg)](https://www.freertos.org/)
[![Standards: ISO 10816-3](https://img.shields.io/badge/Standards-ISO%2010816--3-purple.svg)](docs/ARCHITECTURE.md)

**AegisVibe** is a prototype, dual-core embedded condition-monitoring and predictive maintenance (PdM) node engineered in Modern C (C11) for rotating industrial assets (motors, gearboxes, pumps, and fans).

It combines deterministic signal acquisition, in-place **Cooley-Tukey Radix-2 Fast Fourier Transforms (FFT)**, **4th-moment Kurtosis** impact analysis, and an **adaptive multi-variate TinyML anomaly classifier** running on FreeRTOS under international **ISO 10816-3** mechanical vibration standards.



> **Implementation Status:** The 256-point Radix-2 FFT, Hanning windowing, RMS/crest-factor/kurtosis/skewness extraction, ISO 10816-3 evaluator, distance-based anomaly classifier, and CLI are implemented in C11 and pass native Unity unit tests in GitHub Actions CI. Host simulation uses synthetic vibration waveforms (`hal_accel_mock.c`). The ESP32 FreeRTOS dual-core entry point (`src/main.cpp`) and MPU6050 I2C init helper (`src/hal/hal_accel_mpu6050.cpp`) target `esp32dev`.

---

## Key Highlights

- **Dual-Core FreeRTOS Pipeline**:
  - **Core 1 (Real-Time DSP & Edge-AI)**: 1024 Hz sampling, Hanning-windowed 256-point in-place FFT, statistical feature extraction, and ISO 10816 evaluation. Completely isolated from network latency.
  - **Core 0 (Telemetry, Gateway & CLI)**: Non-blocking MQTT/JSON transmission over Wi-Fi/Serial, and an interactive diagnostic shell.
- **Root-Cause Anomaly Detection**:
  - **Shaft Unbalance**: Detects abnormal 1X fundamental rotational energy concentration.
  - **Shaft Misalignment**: Evaluates 2X harmonic spectral ratios.
  - **Bearing Raceway Defect**: Identifies localized surface spalling using 4th-moment **Kurtosis ($K > 4.5$)** and high-frequency resonant shocks.
  - **Mechanical Looseness**: Diagnoses fractional sub-harmonics ($0.5X$) and harmonic distortion.
- **ISO 10816-3 Evaluator**: Automatically categorizes machine health into **Zone A (Good)**, **Zone B (Satisfactory)**, **Zone C (Alert)**, and **Zone D (Critical Trip)**.
- **Zero Physical Hardware Barrier**:
  - **Full Web Simulation**: Run the entire hardware circuit (ESP32, OLED, MPU6050, LEDs, Pushbuttons) via **Wokwi**.
  - **Native Host Emulation**: Compile and run the complete firmware locally on Windows, macOS, or Linux via GCC/Clang with zero dependencies.
- **Automated CI/CD**: GitHub Actions workflow testing DSP numerical precision, statistical moments, and compiling firmware binaries on every commit.

---

## System Architecture

```mermaid
flowchart TD
    subgraph Core1 ["Core 1: Real-Time Signal Processing & TinyML"]
        A[High-Rate Accel Sample Acquisition\n1024 Hz DMA / Timer] --> B[Sliding Window Buffer\n256 Samples / 250ms]
        B --> C[Time-Domain Feature Extraction\nRMS, Kurtosis, Crest Factor, Skewness]
        B --> D[Hanning Window Function]
        D --> E[In-Place Radix-2 Cooley-Tukey FFT\n256-point Complex]
        E --> F[Single-Sided Magnitude Spectrum\nParabolic Sub-Bin Peak Refinement]
        F --> G[ISO Band Energy Integration\nSub-1X, 1X Fundamental, 2X, High Bearing]
        C & G --> H[TinyML Adaptive Anomaly Classifier\nMulti-Variate Normalized Distance]
        C & G --> I[ISO 10816-3 Severity Evaluator\nZones A / B / C / D]
        H & I --> J[Fault Diagnostic State Machine]
        J --> K[Tri-Color Status GPIOs\nNormal / Warning / Trip]
    end

    subgraph Core0 ["Core 0: Communications, Telemetry & Diagnostics"]
        L[FreeRTOS Telemetry Queue] --> M[JSON Telemetry Serializer]
        M --> N[MQTT over TLS / Serial Telemetry]
        O[Interactive Serial CLI Console] --> P[Runtime Fault Injection & Calibration]
    end

    J -->|FreeRTOS Queue Dispatch| L
    P -.->|Dynamic Fault Trigger| A
```

---

## Machine Health Severity (ISO 10816-3)

| Severity Zone | RMS Velocity Range | Condition Classification | Operational Action |
| :--- | :--- | :--- | :--- |
| **Zone A** | $v_{\text{RMS}} < 1.4\text{ mm/s}$ | **Good** | Newly commissioned machinery; optimal tolerance. |
| **Zone B** | $1.4 \le v_{\text{RMS}} < 2.8\text{ mm/s}$ | **Satisfactory** | Long-term unrestricted continuous operation. |
| **Zone C** | $2.8 \le v_{\text{RMS}} < 4.5\text{ mm/s}$ | **Unsatisfactory** | Limited operational duty; scheduled maintenance required. |
| **Zone D** | $v_{\text{RMS}} \ge 4.5\text{ mm/s}$ | **Unacceptable** | Immediate interlock trip to prevent catastrophic failure. |

---

## Repository Structure

```
aegis-vibe-edge-ai/
├── .github/
│   └── workflows/
│       └── ci.yml             # Automated CI for unit tests and firmware compilation
├── docs/
│   ├── ARCHITECTURE.md        # Technical whitepaper & signal processing mathematical derivation
│   └── HARDWARE_WIRING.md     # Pinout table, ASCII schematic, and Bill of Materials
├── include/
│   ├── aegis_config.h         # System parameters, sampling rates, and thresholds
│   ├── aegis_types.h          # ISO zones, fault classifications, and telemetry structs
│   ├── dsp/
│   │   ├── aegis_fft.h        # In-place Radix-2 FFT and parabolic interpolation
│   │   └── aegis_features.h   # Time-domain moments and spectral energy extraction
│   ├── tinyml/
│   │   ├── anomaly_detector.h # Adaptive distance-based TinyML classifier
│   │   └── iso_10816.h        # ISO severity evaluator
│   ├── hal/
│   │   └── hal_accel.h        # Accelerometer hardware abstraction
│   └── app/
│       ├── app_state.h        # FreeRTOS tasks & application state machine
│       └── cli.h              # Interactive diagnostic console
├── src/
│   ├── main.c                 # FreeRTOS entry point and native host runner
│   ├── dsp/                   # DSP implementations
│   ├── tinyml/                # Edge-AI algorithms
│   ├── hal/                   # Mock synthetic vibration & MPU6050 drivers
│   └── app/                   # Application and CLI implementations
├── tests/
│   ├── unity/                 # Embedded Unity test harness
│   ├── test_fft.c             # FFT mathematical accuracy validation
│   ├── test_features.c        # RMS, Kurtosis, and Crest Factor tests
│   ├── test_anomaly.c         # Fault classification unit tests
│   └── run_tests.py           # Automated host test orchestrator
├── simulation/
│   ├── diagram.json           # Wokwi simulation circuit layout
│   └── wokwi.toml             # Wokwi configuration
├── platformio.ini             # PlatformIO target configuration (ESP32)
├── CMakeLists.txt             # Native CMake configuration for host builds
├── LICENSE                    # Apache-2.0 Open Source License
└── README.md                  # Project documentation
```

---

## Quick Start: Host Simulation & Testing

You do **not** need physical hardware to run and verify this project. You can run the entire test suite and native emulator directly on your machine:

### 1. Run Automated Unit Tests
```bash
python tests/run_tests.py
```
*Output:*
```text
=================================================================
  AegisVibe Automated Embedded Test Suite
=================================================================
[TOOLCHAIN] Using compiler: gcc

--> Building & Running: Fast Fourier Transform (FFT & Windowing)
    [PASS] Fast Fourier Transform (FFT & Windowing)
      PASS: test_fft_recovers_known_frequency (Detected: 60.00 Hz)
      PASS: test_fft_windowing_attenuates_spectral_leakage
--> Building & Running: Time-Domain Feature Extraction (RMS & Kurtosis)
    [PASS] Time-Domain Feature Extraction (RMS & Kurtosis)
      PASS: test_rms_sine_wave (Expected: 1.414, Actual: 1.414)
      PASS: test_kurtosis_detects_impulse_spikes (Kurtosis: 481.20, Crest: 22.17)
--> Building & Running: ISO 10816-3 & TinyML Anomaly Classifier
    [PASS] ISO 10816-3 & TinyML Anomaly Classifier
      PASS: test_iso_10816_zones (All boundary thresholds confirmed)
      PASS: test_anomaly_detector_bearing_classification (Score: 1.00, Fault: BEARING RACEWAY DEFECT)
-----------------------------------------------------------------
ALL EMBEDDED TEST SUITES PASSED SUCCESSFULLY.
```

### 2. Build and Run the Native Host Simulator
```bash
gcc -Iinclude -o aegis_simulator src/main.c src/dsp/aegis_fft.c src/dsp/aegis_features.c src/tinyml/iso_10816.c src/tinyml/anomaly_detector.c src/hal/hal_accel_mock.c src/app/app_state.c src/app/cli.c -lm
./aegis_simulator
```

---

## Wokwi Hardware Simulation

A complete virtual breadboard layout is provided in `simulation/diagram.json`:
- **MCU**: ESP32 DevKit v1
- **Sensor**: MPU6050 6-Axis Accelerometer (I2C)
- **Display**: SSD1306 128x64 OLED
- **Indicators**: Green (Normal), Yellow (Warning), Red (Critical Trip) LEDs
- **Controls**: Pushbuttons for bench fault injection and baseline calibration

To run in VS Code:
1. Install the **Wokwi Simulator** extension.
2. Open `simulation/diagram.json`.
3. Press **F1** and select `Wokwi: Start Simulator`.

---

## Interactive Diagnostic CLI

Connect via Serial at `115200 baud` to dynamically inspect or inject synthetic industrial faults:

```text
=== AegisVibe Edge-AI Diagnostic CLI ===
  help                           - Show this help menu
  status                         - Print current machine status
  inject <fault>                 - Inject fault: none, unbalance, misalign, looseness, bearing
  calibrate                      - Re-trigger baseline learning
  metrics                        - Output full JSON telemetry snapshot
```

Example Telemetry Snapshot:
```json
{
  "seq": 42,
  "time_ms": 10500,
  "zone": "ZONE B: SATISFACTORY (Continuous Operation)",
  "fault": "BEARING RACEWAY DEFECT (Impulsive Spall)",
  "anomaly_score": 1.000,
  "metrics": {
    "rms_mms": 1.536,
    "peak_to_peak": 7.143,
    "crest_factor": 3.86,
    "kurtosis": 6.72,
    "skewness": 2.02,
    "dominant_hz": 104.8,
    "spectral_pwr": 1.679,
    "band_1x": 0.244,
    "band_2x": 0.000,
    "band_bearing": 0.855
  },
  "temp_c": 42.5
}
```

---

## Target Hardware Compilation (PlatformIO)

To build and flash to physical ESP32 hardware:
```bash
pio run -e esp32dev --target upload
pio device monitor -b 115200
```

---

## Author & License

- **Author**: Harshavardhan ([@harshavardhan-estd](https://github.com/harshavardhan-estd))
- **License**: Distributed under the [Apache-2.0 License](LICENSE).
