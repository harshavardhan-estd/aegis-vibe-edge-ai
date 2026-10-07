/**
 * @file app_state.c
 * @brief Application state machine, processing pipeline, and telemetry formatting.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "app/app_state.h"
#include "hal/hal_accel.h"
#include "dsp/aegis_fft.h"
#include "dsp/aegis_features.h"
#include "tinyml/iso_10816.h"
#include "tinyml/anomaly_detector.h"
#include <stdio.h>
#include <string.h>

/* Static allocation for zero heap fragmentation */
static float              s_raw_samples[AEGIS_FFT_SIZE];
static complex_float_t    s_fft_buffer[AEGIS_FFT_SIZE];
static float              s_magnitudes[AEGIS_FFT_SIZE / 2];
static anomaly_detector_t s_detector;
static aegis_mode_t       s_current_mode = MODE_LEARNING_BASELINE;
static uint32_t           s_sequence_counter = 0;
static app_state_t        s_state = STATE_INIT;

aegis_status_t app_init(void) {
    hal_accel_init(AEGIS_SAMPLING_RATE_HZ);
    anomaly_detector_init(&s_detector);

    s_current_mode = MODE_LEARNING_BASELINE;
    s_sequence_counter = 0;
    s_state = STATE_CALIBRATING;

    return AEGIS_OK;
}

void app_set_mode(aegis_mode_t mode) {
    s_current_mode = mode;
}

aegis_mode_t app_get_mode(void) {
    return s_current_mode;
}

aegis_status_t app_dsp_step(telemetry_packet_t *packet) {
    if (packet == NULL) {
        return AEGIS_ERR_NULL_PTR;
    }

    /* 1. Acquire raw sample window */
    aegis_status_t status = hal_accel_read_block(s_raw_samples, AEGIS_FFT_SIZE);
    if (status != AEGIS_OK) {
        return status;
    }

    /* 2. Statistical Time-Domain Feature Extraction */
    vibration_features_t features;
    memset(&features, 0, sizeof(features));
    aegis_features_extract_time_domain(s_raw_samples, AEGIS_FFT_SIZE, &features);

    /* 3. Prepare FFT Complex Buffer with Hanning Window */
    for (size_t i = 0; i < AEGIS_FFT_SIZE; i++) {
        s_fft_buffer[i].real = s_raw_samples[i];
        s_fft_buffer[i].imag = 0.0f;
    }

    /* Apply Hanning Window to real component */
    float temp_window[AEGIS_FFT_SIZE];
    for (size_t i = 0; i < AEGIS_FFT_SIZE; i++) {
        temp_window[i] = s_fft_buffer[i].real;
    }
    aegis_dsp_apply_window(temp_window, AEGIS_FFT_SIZE, WINDOW_HANNING);
    for (size_t i = 0; i < AEGIS_FFT_SIZE; i++) {
        s_fft_buffer[i].real = temp_window[i];
    }

    /* 4. Compute In-Place Radix-2 FFT */
    aegis_dsp_fft(s_fft_buffer, AEGIS_FFT_SIZE, false);

    /* 5. Compute Single-Sided Magnitude Spectrum */
    aegis_dsp_compute_magnitudes(s_fft_buffer, s_magnitudes, AEGIS_FFT_SIZE);

    /* 6. Extract Frequency-Domain and ISO Energy Bands */
    aegis_features_extract_frequency_domain(s_magnitudes, AEGIS_FFT_SIZE / 2,
                                           (float)AEGIS_SAMPLING_RATE_HZ,
                                           AEGIS_NOMINAL_RPM,
                                           &features);

    /* 7. Classify ISO 10816 Severity */
    iso_zone_t zone = iso10816_classify_zone(features.rms);

    /* 8. Execute TinyML Anomaly Detector */
    float anomaly_score = 0.0f;
    fault_type_t fault = FAULT_NONE;
    anomaly_detector_process(&s_detector, &features, s_current_mode, &anomaly_score, &fault);

    /* If learning complete, transition automatically to monitoring */
    if (s_current_mode == MODE_LEARNING_BASELINE && s_detector.baseline.is_calibrated) {
        s_current_mode = MODE_MONITORING;
        s_state = STATE_NORMAL_DUTY;
    }

    /* Update Top-Level State Machine */
    if (zone == ISO_ZONE_D_UNACCEPTABLE) {
        s_state = STATE_CRITICAL_TRIP;
    } else if (zone == ISO_ZONE_C_UNSATISFACTORY || anomaly_score > 0.65f) {
        s_state = STATE_WARNING_ALERT;
    } else if (s_detector.baseline.is_calibrated) {
        s_state = STATE_NORMAL_DUTY;
    }

    /* 9. Populate Output Telemetry Packet */
    packet->sequence_id = s_sequence_counter++;
    packet->timestamp_ms = packet->sequence_id * ((AEGIS_FFT_SIZE * 1000) / AEGIS_SAMPLING_RATE_HZ);
    packet->mode = s_current_mode;
    packet->iso_zone = zone;
    packet->detected_fault = fault;
    packet->anomaly_score = anomaly_score;
    packet->features = features;
    packet->mcu_temperature_c = 42.5f; /* Baseline MCU temperature */

    return AEGIS_OK;
}

int app_telemetry_format_json(const telemetry_packet_t *packet, char *buffer, size_t max_len) {
    if (packet == NULL || buffer == NULL || max_len == 0) {
        return 0;
    }

    return snprintf(buffer, max_len,
        "{"
        "\"seq\":%lu,"
        "\"time_ms\":%lu,"
        "\"zone\":\"%s\","
        "\"fault\":\"%s\","
        "\"anomaly_score\":%.3f,"
        "\"metrics\":{"
            "\"rms_mms\":%.3f,"
            "\"peak_to_peak\":%.3f,"
            "\"crest_factor\":%.2f,"
            "\"kurtosis\":%.2f,"
            "\"skewness\":%.2f,"
            "\"dominant_hz\":%.1f,"
            "\"spectral_pwr\":%.3f,"
            "\"band_1x\":%.3f,"
            "\"band_2x\":%.3f,"
            "\"band_bearing\":%.3f"
        "},"
        "\"temp_c\":%.1f"
        "}",
        (unsigned long)packet->sequence_id,
        (unsigned long)packet->timestamp_ms,
        iso10816_zone_to_string(packet->iso_zone),
        anomaly_detector_fault_to_string(packet->detected_fault),
        packet->anomaly_score,
        packet->features.rms,
        packet->features.peak_to_peak,
        packet->features.crest_factor,
        packet->features.kurtosis,
        packet->features.skewness,
        packet->features.dominant_freq_hz,
        packet->features.total_spectral_power,
        packet->features.band_1x_energy,
        packet->features.band_2x_harmonic,
        packet->features.band_high_bearing,
        packet->mcu_temperature_c
    );
}
