/**
 * @file aegis_config.h
 * @brief System configuration, DSP window sizes, hardware pins, and thresholds.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#ifndef AEGIS_CONFIG_H
#define AEGIS_CONFIG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Signal Acquisition & DSP Parameters
 * ========================================================================= */
#define AEGIS_SAMPLING_RATE_HZ         1024U    ///< Sampling frequency (Hz)
#define AEGIS_FFT_SIZE                 256U     ///< Must be a power of 2 (256 bins -> 4 Hz resolution)
#define AEGIS_WINDOW_STRIDE            128U     ///< 50% overlap for spectral processing
#define AEGIS_NOMINAL_RPM              1800.0f  ///< Standard 4-pole induction motor (30.0 Hz 1X)
#define AEGIS_FUNDAMENTAL_FREQ_HZ      (AEGIS_NOMINAL_RPM / 60.0f) ///< 30 Hz

/* =========================================================================
 * ISO 10816-3 Thresholds for Class II Machines (Medium Electric Motors 15-75kW)
 * Velocity RMS thresholds in mm/s
 * ========================================================================= */
#define ISO_ZONE_A_MAX_RMS             1.40f    ///< Good / New Machine (< 1.4 mm/s)
#define ISO_ZONE_B_MAX_RMS             2.80f    ///< Acceptable for long-term continuous duty
#define ISO_ZONE_C_MAX_RMS             4.50f    ///< Warning / Maintenance Required
/* Anything above 4.50f is Zone D: Unacceptable / Emergency Trip */

/* Bearing Impact Defect Heuristics */
#define AEGIS_KURTOSIS_HEALTHY_MAX     3.50f    ///< Normal Gaussian distribution kurtosis ~ 3.0
#define AEGIS_KURTOSIS_BEARING_ALERT   5.00f    ///< High peak impacts indicate bearing raceway spalling
#define AEGIS_CREST_FACTOR_ALERT       4.20f    ///< Ratio of Peak to RMS indicative of shock waves

/* Baseline Learning */
#define AEGIS_BASELINE_LEARN_WINDOWS   32U      ///< Number of windows to compute healthy baseline

/* =========================================================================
 * FreeRTOS Task Configuration & Dual-Core Affinity
 * ========================================================================= */
#define AEGIS_DSP_CORE                 1        ///< Pinned to Core 1 for zero-jitter math
#define AEGIS_COMM_CORE                0        ///< Pinned to Core 0 for WiFi/MQTT/BLE/CLI

#define AEGIS_DSP_TASK_STACK_SIZE      4096U    ///< Words
#define AEGIS_DSP_TASK_PRIORITY        5U       ///< High priority

#define AEGIS_COMM_TASK_STACK_SIZE     4096U    ///< Words
#define AEGIS_COMM_TASK_PRIORITY       3U       ///< Medium priority

#define AEGIS_CLI_TASK_STACK_SIZE      3072U    ///< Words
#define AEGIS_CLI_TASK_PRIORITY        2U       ///< Low priority

#define AEGIS_TELEMETRY_QUEUE_LEN      8U       ///< Queue depth between Core 1 and Core 0

/* =========================================================================
 * Hardware & Simulation Pinout (ESP32 DevKit v1)
 * ========================================================================= */
#define PIN_I2C_SDA                    21       ///< I2C Data (MPU6050 / SSD1306)
#define PIN_I2C_SCL                    22       ///< I2C Clock (MPU6050 / SSD1306)

#define PIN_LED_NORMAL                 2        ///< Green LED: Machine Healthy (Zone A/B)
#define PIN_LED_WARNING                4        ///< Yellow LED: Maintenance Alert (Zone C)
#define PIN_LED_CRITICAL               15       ///< Red LED: Trip / Fault Triggered (Zone D)

#define PIN_BTN_FAULT_INJECT           18       ///< Button: Toggle Synthetic Fault Injection
#define PIN_BTN_CALIBRATE              19       ///< Button: Re-baseline / Calibrate Sensor

#ifdef __cplusplus
}
#endif

#endif /* AEGIS_CONFIG_H */
