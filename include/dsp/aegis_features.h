/**
 * @file aegis_features.h
 * @brief Statistical time-domain and frequency-domain feature extraction.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#ifndef AEGIS_FEATURES_H
#define AEGIS_FEATURES_H

#include <stddef.h>
#include "aegis_types.h"
#include "aegis_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Computes all statistical time-domain features from raw vibration waveform.
 *
 * @param[in]  samples   Raw vibration acceleration/velocity samples.
 * @param[in]  n         Number of samples.
 * @param[out] features  Pointer to destination feature struct.
 * @return aegis_status_t AEGIS_OK on success, or error code.
 */
aegis_status_t aegis_features_extract_time_domain(const float *samples, size_t n,
                                                  vibration_features_t *features);

/**
 * @brief Computes frequency-domain and ISO band spectral energies from magnitude spectrum.
 *
 * @param[in]  magnitudes Single-sided magnitude spectrum (size n_half).
 * @param[in]  n_half     Number of frequency bins.
 * @param[in]  fs         Sampling frequency in Hz.
 * @param[in]  rpm        Machine running speed in revolutions per minute.
 * @param[out] features   Pointer to destination feature struct to populate.
 * @return aegis_status_t AEGIS_OK on success, or error code.
 */
aegis_status_t aegis_features_extract_frequency_domain(const float *magnitudes, size_t n_half,
                                                       float fs, float rpm,
                                                       vibration_features_t *features);

#ifdef __cplusplus
}
#endif

#endif /* AEGIS_FEATURES_H */
