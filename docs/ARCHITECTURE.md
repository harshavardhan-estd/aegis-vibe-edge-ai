# AegisVibe System Architecture & Engineering Specification

AegisVibe is an industrial-grade, dual-core embedded condition monitoring and predictive maintenance node built on FreeRTOS and modern C. It monitors rotating industrial assets (electric motors, pumps, gearboxes, compressors) by performing high-frequency vibration signal analysis, statistical feature extraction, in-place Fast Fourier Transforms (FFT), and edge anomaly classification in accordance with **ISO 10816-3**.

---

## 1. High-Level Architectural Pipeline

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

## 2. Dual-Core FreeRTOS Task Partitioning

| Task Name | Affinity | Priority | Stack Size | Function |
| :--- | :--- | :--- | :--- | :--- |
| `task_dsp_core1` | **Core 1** | `5` (High) | 4096 Words | Deterministic 1024 Hz sampling, FFT, statistical moments, TinyML inference, and GPIO indicator latching. Free from network jitter. |
| `task_comm_core0`| **Core 0** | `3` (Medium)| 4096 Words | Dequeues inference packets, formats standard JSON payloads for industrial IoT brokers, and handles network telemetry. |
| `cli_handler` | **Core 0** | `2` (Low) | 3072 Words | Non-blocking UART parser for operator diagnostic commands and synthetic bench fault injection. |

---

## 3. Signal Processing & Mathematical Formulations

### 3.1 Time-Domain Statistical Moments
- **Root Mean Square (RMS)**: Velocity/acceleration vibration energy:
  $$x_{\text{RMS}} = \sqrt{\frac{1}{N} \sum_{i=0}^{N-1} x_i^2}$$
- **Kurtosis ($K$)**: 4th statistical moment, critical for identifying localized ball bearing surface spalling:
  $$K = \frac{\frac{1}{N}\sum_{i=0}^{N-1}(x_i - \bar{x})^4}{\sigma^4}$$
  *Healthy machine vibration adheres to a Gaussian distribution ($K \approx 3.0$). Repetitive impulsive impacts from bearing raceway defects produce sharp peaks ($K > 4.5$).*
- **Crest Factor ($CF$)**:
  $$CF = \frac{\max(|x|)}{x_{\text{RMS}}}$$

### 3.2 Spectral Analysis & Peak Refinement
- **Hanning Window**: Attenuates spectral leakage caused by finite window truncation:
  $$w[n] = 0.5 \cdot \left(1 - \cos\left(\frac{2\pi n}{N-1}\right)\right)$$
- **Parabolic Sub-Bin Peak Interpolation**:
  Recovers actual peak frequency with sub-hertz accuracy between discrete FFT bins ($\alpha = M[k-1], \beta = M[k], \gamma = M[k+1]$):
  $$\delta = \frac{1}{2} \frac{\alpha - \gamma}{\alpha - 2\beta + \gamma}, \quad f_{\text{peak}} = (k + \delta) \cdot \Delta f$$

---

## 4. ISO 10816-3 Industrial Vibration Standards

Vibration severity guidelines for medium electric machines (15 kW - 75 kW):

| Severity Zone | RMS Velocity Range | Condition Classification | Operational Action |
| :--- | :--- | :--- | :--- |
| **Zone A** | $v_{\text{RMS}} < 1.4\text{ mm/s}$ | **Good** | Newly commissioned machinery; optimal tolerance. |
| **Zone B** | $1.4 \le v_{\text{RMS}} < 2.8\text{ mm/s}$ | **Satisfactory** | Long-term unrestricted continuous operation. |
| **Zone C** | $2.8 \le v_{\text{RMS}} < 4.5\text{ mm/s}$ | **Unsatisfactory** | Limited operational duty; scheduled maintenance required. |
| **Zone D** | $v_{\text{RMS}} \ge 4.5\text{ mm/s}$ | **Unacceptable** | Immediate interlock trip to prevent catastrophic failure. |
