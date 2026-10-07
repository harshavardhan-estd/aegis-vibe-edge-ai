/**
 * @file anomaly_detector.c
 * @brief TinyML Adaptive Anomaly Detection and Root-Cause Fault Classifier.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "tinyml/anomaly_detector.h"
#include <math.h>
#include <string.h>

#define EPSILON 1e-6f

aegis_status_t anomaly_detector_init(anomaly_detector_t *detector) {
    if (detector == NULL) {
        return AEGIS_ERR_NULL_PTR;
    }

    memset(detector, 0, sizeof(anomaly_detector_t));

    /* Seed default nominal values before online calibration finishes */
    detector->baseline.feature_means[0] = 0.80f;  /* RMS ~ 0.8 mm/s */
    detector->baseline.feature_means[1] = 3.00f;  /* Kurtosis ~ 3.0 */
    detector->baseline.feature_means[2] = 2.20f;  /* Crest Factor ~ 2.2 */
    detector->baseline.feature_means[3] = 0.50f;  /* 1X Energy */
    detector->baseline.feature_means[4] = 0.05f;  /* High bearing energy */

    for (int i = 0; i < ANOMALY_FEATURE_COUNT; i++) {
        detector->baseline.feature_stds[i] = 0.15f * detector->baseline.feature_means[i];
    }
    detector->baseline.is_calibrated = false;

    return AEGIS_OK;
}

static void pack_features(const vibration_features_t *f, float out[ANOMALY_FEATURE_COUNT]) {
    out[0] = f->rms;
    out[1] = f->kurtosis;
    out[2] = f->crest_factor;
    out[3] = f->band_1x_energy;
    out[4] = f->band_high_bearing;
}

static fault_type_t classify_fault_heuristics(const vibration_features_t *f, float anomaly_score) {
    if (anomaly_score < 0.35f) {
        return FAULT_NONE;
    }

    /* Bearing Defect: High Kurtosis and High-Frequency Energy */
    if (f->kurtosis >= AEGIS_KURTOSIS_BEARING_ALERT || f->crest_factor >= AEGIS_CREST_FACTOR_ALERT) {
        if (f->band_high_bearing > (0.25f * f->total_spectral_power)) {
            return FAULT_BEARING_DEFECT;
        }
    }

    /* Shaft Unbalance: 1X fundamental dominates total spectrum */
    if (f->total_spectral_power > EPSILON) {
        const float ratio_1x = f->band_1x_energy / f->total_spectral_power;
        if (ratio_1x > 0.55f && f->rms > ISO_ZONE_A_MAX_RMS) {
            return FAULT_SHAFT_UNBALANCE;
        }

        /* Misalignment: 2X harmonic exceeds 35% of total power */
        const float ratio_2x = f->band_2x_harmonic / f->total_spectral_power;
        if (ratio_2x > 0.35f) {
            return FAULT_MISALIGNMENT;
        }

        /* Mechanical Looseness: Sub-synchronous energy elevated */
        const float ratio_sub_1x = f->band_sub_1x_energy / f->total_spectral_power;
        if (ratio_sub_1x > 0.30f) {
            return FAULT_MECHANICAL_LOOSENESS;
        }
    }

    return (f->rms > ISO_ZONE_B_MAX_RMS) ? FAULT_SHAFT_UNBALANCE : FAULT_NONE;
}

aegis_status_t anomaly_detector_process(anomaly_detector_t *detector,
                                        const vibration_features_t *features,
                                        aegis_mode_t mode,
                                        float *anomaly_score,
                                        fault_type_t *fault) {
    if (detector == NULL || features == NULL || anomaly_score == NULL || fault == NULL) {
        return AEGIS_ERR_NULL_PTR;
    }

    float current_vector[ANOMALY_FEATURE_COUNT];
    pack_features(features, current_vector);

    /* If in baseline learning mode, update online moments */
    if (mode == MODE_LEARNING_BASELINE) {
        for (int i = 0; i < ANOMALY_FEATURE_COUNT; i++) {
            detector->baseline.feature_sum[i] += current_vector[i];
            detector->baseline.feature_sum_sq[i] += (current_vector[i] * current_vector[i]);
        }
        detector->baseline.window_count++;

        if (detector->baseline.window_count >= AEGIS_BASELINE_LEARN_WINDOWS) {
            const float count = (float)detector->baseline.window_count;
            for (int i = 0; i < ANOMALY_FEATURE_COUNT; i++) {
                detector->baseline.feature_means[i] = detector->baseline.feature_sum[i] / count;
                const float mean = detector->baseline.feature_means[i];
                const float variance = (detector->baseline.feature_sum_sq[i] / count) - (mean * mean);
                detector->baseline.feature_stds[i] = (variance > EPSILON) ? sqrtf(variance) : (0.1f * mean);
            }
            detector->baseline.is_calibrated = true;
        }

        *anomaly_score = 0.0f;
        *fault = FAULT_NONE;
        return AEGIS_OK;
    }

    /* Compute Multi-Variate Normalized Distance */
    float distance_sum = 0.0f;
    for (int i = 0; i < ANOMALY_FEATURE_COUNT; i++) {
        const float mean = detector->baseline.feature_means[i];
        const float std = fmaxf(detector->baseline.feature_stds[i], 0.05f * mean);
        const float z_score = fabsf(current_vector[i] - mean) / std;

        /* Sigmoidal saturation for bounded 0.0 - 1.0 scoring */
        const float normalized_dev = (z_score > 3.0f) ? 1.0f : (z_score / 3.0f);
        distance_sum += normalized_dev;
    }

    float score = distance_sum / (float)ANOMALY_FEATURE_COUNT;
    if (score > 1.0f) score = 1.0f;
    if (score < 0.0f) score = 0.0f;

    fault_type_t diagnosed = classify_fault_heuristics(features, score);

    detector->latest_anomaly_score = score;
    detector->latest_fault = diagnosed;

    *anomaly_score = score;
    *fault = diagnosed;

    return AEGIS_OK;
}

const char* anomaly_detector_fault_to_string(fault_type_t fault) {
    switch (fault) {
        case FAULT_NONE:                 return "NORMAL (Baseline Operations)";
        case FAULT_SHAFT_UNBALANCE:      return "SHAFT UNBALANCE (1X Mass Asymmetry)";
        case FAULT_MISALIGNMENT:         return "SHAFT MISALIGNMENT (2X Angular/Parallel)";
        case FAULT_MECHANICAL_LOOSENESS: return "MECHANICAL LOOSENESS (Harmonic Rattling)";
        case FAULT_BEARING_DEFECT:       return "BEARING RACEWAY DEFECT (Impulsive Spall)";
        case FAULT_SENSOR_SATURATION:    return "SENSOR SATURATION / WIRING FAULT";
        default:                         return "UNKNOWN ANOMALY";
    }
}
