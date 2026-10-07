/**
 * @file aegis_types.h
 * @brief Common types, enumerations, and status codes for AegisVibe.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#ifndef AEGIS_TYPES_H
#define AEGIS_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief System-wide status return codes.
 */
typedef enum {
    AEGIS_OK                  =  0,
    AEGIS_ERR_GENERIC         = -1,
    AEGIS_ERR_INVALID_PARAM   = -2,
    AEGIS_ERR_NULL_PTR        = -3,
    AEGIS_ERR_BUFFER_OVERFLOW = -4,
    AEGIS_ERR_TIMEOUT         = -5,
    AEGIS_ERR_NOT_READY       = -6,
    AEGIS_ERR_CALIBRATION     = -7
} aegis_status_t;

/**
 * @brief Machine Health Evaluation Zones based on ISO 10816-3 (Class I/II Machines).
 */
typedef enum {
    ISO_ZONE_A_GOOD           = 0,  ///< Newly commissioned machines; optimal condition
    ISO_ZONE_B_SATISFACTORY   = 1,  ///< Unrestricted continuous long-term operation
    ISO_ZONE_C_UNSATISFACTORY = 2,  ///< Limited operation; maintenance intervention required
    ISO_ZONE_D_UNACCEPTABLE   = 3   ///< Vibration causes damage; immediate shutdown required
} iso_zone_t;

/**
 * @brief Specific Mechanical Fault Diagnostic Classifications.
 */
typedef enum {
    FAULT_NONE                 = 0,  ///< Normal baseline operation
    FAULT_SHAFT_UNBALANCE      = 1,  ///< High 1X fundamental shaft frequency amplitude
    FAULT_MISALIGNMENT         = 2,  ///< Elevated 2X harmonic with phase shift
    FAULT_MECHANICAL_LOOSENESS = 3,  ///< Multiple integer and fractional harmonics
    FAULT_BEARING_DEFECT       = 4,  ///< High kurtosis, impulsive impacts, high-frequency energy
    FAULT_SENSOR_SATURATION    = 5   ///< Accelerometer clipping / physical disconnect
} fault_type_t;

/**
 * @brief System Operating Modes.
 */
typedef enum {
    MODE_MONITORING        = 0,  ///< Continuous real-time inference and telemetry
    MODE_LEARNING_BASELINE = 1,  ///< Acquiring healthy baseline profile (first 100 windows)
    MODE_FAULT_INJECTION   = 2,  ///< Synthetic fault injection for validation & bench testing
    MODE_CALIBRATION       = 3   ///< DC offset and sensor bias calibration
} aegis_mode_t;

/**
 * @brief Extracted Time-Domain and Frequency-Domain Vibration Features.
 */
typedef struct {
    /* Time-Domain Features */
    float rms;                 ///< Root Mean Square velocity/acceleration (mm/s or g)
    float peak_to_peak;        ///< Maximum peak-to-peak amplitude
    float crest_factor;        ///< Peak / RMS ratio (sensitive to bearing impacts)
    float kurtosis;            ///< 4th statistical moment (impulsiveness indicator; normal ~ 3.0)
    float skewness;            ///< 3rd statistical moment (waveform asymmetry)
    float variance;            ///< Statistical dispersion around the mean

    /* Frequency-Domain Features */
    float dominant_freq_hz;    ///< Frequency bin with maximum spectral power (Hz)
    float dominant_magnitude;  ///< Spectral magnitude at dominant frequency
    float total_spectral_power;///< Total integrated energy across spectrum
    float band_sub_1x_energy;  ///< Sub-synchronous band (< 1X running speed)
    float band_1x_energy;      ///< Fundamental shaft rotation band (1X)
    float band_2x_harmonic;    ///< 2X misalignment harmonic band
    float band_high_bearing;   ///< High-frequency band (> 5X, bearing defect frequencies)
} vibration_features_t;

/**
 * @brief Structured Telemetry Packet for IoT / Edge Gateway Transmission.
 */
typedef struct {
    uint32_t             sequence_id;      ///< Incrementing message counter
    uint32_t             timestamp_ms;     ///< System uptime in milliseconds
    aegis_mode_t         mode;             ///< Current operational mode
    iso_zone_t           iso_zone;         ///< ISO 10816-3 severity rating
    fault_type_t         detected_fault;   ///< Identified root-cause anomaly
    float                anomaly_score;    ///< Anomaly index (0.0 to 1.0, 1.0 = severe)
    vibration_features_t features;         ///< Statistical and spectral feature vector
    float                mcu_temperature_c;///< Internal chip temperature in Celsius
} telemetry_packet_t;

#ifdef __cplusplus
}
#endif

#endif /* AEGIS_TYPES_H */
