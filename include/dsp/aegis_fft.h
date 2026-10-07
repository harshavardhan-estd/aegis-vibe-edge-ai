/**
 * @file aegis_fft.h
 * @brief High-performance In-Place Radix-2 Cooley-Tukey Fast Fourier Transform.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#ifndef AEGIS_FFT_H
#define AEGIS_FFT_H

#include <stdint.h>
#include <stddef.h>
#include "aegis_types.h"
#include "aegis_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Complex floating-point number.
 */
typedef struct {
    float real;
    float imag;
} complex_float_t;

/**
 * @brief Window function types.
 */
typedef enum {
    WINDOW_RECTANGULAR = 0,
    WINDOW_HANNING     = 1,
    WINDOW_HAMMING     = 2,
    WINDOW_BLACKMAN    = 3
} aegis_window_type_t;

/**
 * @brief Applies a window function to real-valued input samples.
 *
 * @param[in,out] samples Pointer to raw sample array of size N.
 * @param[in]     n       Number of samples (must be power of 2).
 * @param[in]     type    Window function type.
 * @return aegis_status_t AEGIS_OK on success, or error code.
 */
aegis_status_t aegis_dsp_apply_window(float *samples, size_t n, aegis_window_type_t type);

/**
 * @brief Computes Radix-2 Fast Fourier Transform in-place.
 *
 * @param[in,out] buffer Pointer to complex array of length N (power of 2).
 * @param[in]     n      Length of the FFT (e.g., 256).
 * @param[in]     inverse If true, computes Inverse FFT; else Forward FFT.
 * @return aegis_status_t AEGIS_OK on success, or error code.
 */
aegis_status_t aegis_dsp_fft(complex_float_t *buffer, size_t n, bool inverse);

/**
 * @brief Computes single-sided magnitude spectrum from FFT complex output.
 *
 * @param[in]  fft_data   Complex array of size N.
 * @param[out] magnitudes Real array of size N/2 containing absolute amplitudes.
 * @param[in]  n          Full FFT size.
 * @return aegis_status_t AEGIS_OK on success, or error code.
 */
aegis_status_t aegis_dsp_compute_magnitudes(const complex_float_t *fft_data, float *magnitudes, size_t n);

/**
 * @brief Finds the dominant frequency peak in the magnitude spectrum.
 *
 * @param[in]  magnitudes Single-sided magnitude spectrum (size N/2).
 * @param[in]  n_half     Number of single-sided bins (N/2).
 * @param[in]  fs         Sampling frequency in Hz.
 * @param[out] peak_freq  Calculated dominant frequency in Hz.
 * @param[out] peak_mag   Calculated peak magnitude.
 * @return aegis_status_t AEGIS_OK on success, or error code.
 */
aegis_status_t aegis_dsp_find_dominant_peak(const float *magnitudes, size_t n_half, float fs,
                                            float *peak_freq, float *peak_mag);

#ifdef __cplusplus
}
#endif

#endif /* AEGIS_FFT_H */
