/**
 * @file anomaly_detector.h
 * @brief TinyML Adaptive Anomaly Detection and Root-Cause Fault Classifier.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#ifndef ANOMALY_DETECTOR_H
#define ANOMALY_DETECTOR_H

#include <stdint.h>
#include <stdbool.h>
#include "aegis_types.h"
#include "aegis_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ANOMALY_FEATURE_COUNT 5

/**
 * @brief Learned baseline profile representing a healthy machine.
 */
typedef struct {
    float    feature_means[ANOMALY_FEATURE_COUNT];
    float    feature_stds[ANOMALY_FEATURE_COUNT];
    float    feature_sum[ANOMALY_FEATURE_COUNT];
    float    feature_sum_sq[ANOMALY_FEATURE_COUNT];
    uint32_t window_count;
    bool     is_calibrated;
} baseline_profile_t;

/**
 * @brief State structure for the anomaly detector.
 */
typedef struct {
    baseline_profile_t baseline;
    float              latest_anomaly_score;
    fault_type_t       latest_fault;
} anomaly_detector_t;

/**
 * @brief Initializes the anomaly detection engine.
 *
 * @param[out] detector Pointer to anomaly detector instance.
 * @return aegis_status_t AEGIS_OK on success.
 */
aegis_status_t anomaly_detector_init(anomaly_detector_t *detector);

/**
 * @brief Feeds a newly extracted feature vector to the anomaly detector.
 *
 * @param[in,out] detector  Pointer to anomaly detector.
 * @param[in]     features  Extracted vibration features.
 * @param[in]     mode      Operational mode (learning vs monitoring).
 * @param[out]    anomaly_score Output score from 0.0 (normal) to 1.0 (severe).
 * @param[out]    fault     Identified root cause fault.
 * @return aegis_status_t AEGIS_OK on success.
 */
aegis_status_t anomaly_detector_process(anomaly_detector_t *detector,
                                        const vibration_features_t *features,
                                        aegis_mode_t mode,
                                        float *anomaly_score,
                                        fault_type_t *fault);

/**
 * @brief Returns human-readable description for a diagnosed fault.
 *
 * @param[in] fault Fault type enum.
 * @return const char* Fault description string.
 */
const char* anomaly_detector_fault_to_string(fault_type_t fault);

#ifdef __cplusplus
}
#endif

#endif /* ANOMALY_DETECTOR_H */
