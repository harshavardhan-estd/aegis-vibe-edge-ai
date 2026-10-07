/**
 * @file aegis_fft.c
 * @brief High-performance In-Place Radix-2 Cooley-Tukey FFT implementation.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "dsp/aegis_fft.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

/**
 * @brief Internal helper: Reverse bit order for Radix-2 permutation.
 */
static uint32_t reverse_bits(uint32_t val, uint32_t bits) {
    uint32_t rev = 0;
    for (uint32_t i = 0; i < bits; i++) {
        rev = (rev << 1) | (val & 1U);
        val >>= 1;
    }
    return rev;
}

aegis_status_t aegis_dsp_apply_window(float *samples, size_t n, aegis_window_type_t type) {
    if (samples == NULL || n == 0) {
        return AEGIS_ERR_NULL_PTR;
    }

    if (type == WINDOW_RECTANGULAR) {
        return AEGIS_OK;
    }

    const float n_minus_1 = (float)(n - 1);
    for (size_t i = 0; i < n; i++) {
        float factor = 1.0f;
        const float ratio = (float)i / n_minus_1;

        switch (type) {
            case WINDOW_HANNING:
                factor = 0.5f * (1.0f - cosf(2.0f * (float)M_PI * ratio));
                break;
            case WINDOW_HAMMING:
                factor = 0.54f - 0.46f * cosf(2.0f * (float)M_PI * ratio);
                break;
            case WINDOW_BLACKMAN:
                factor = 0.42f - 0.50f * cosf(2.0f * (float)M_PI * ratio) +
                         0.08f * cosf(4.0f * (float)M_PI * ratio);
                break;
            default:
                break;
        }
        samples[i] *= factor;
    }

    return AEGIS_OK;
}

aegis_status_t aegis_dsp_fft(complex_float_t *buffer, size_t n, bool inverse) {
    if (buffer == NULL) {
        return AEGIS_ERR_NULL_PTR;
    }

    /* Verify N is a power of 2 */
    if ((n == 0) || ((n & (n - 1)) != 0)) {
        return AEGIS_ERR_INVALID_PARAM;
    }

    /* Calculate number of bits */
    uint32_t bits = 0;
    while ((1U << bits) < n) {
        bits++;
    }

    /* Bit-reversal permutation */
    for (uint32_t i = 0; i < n; i++) {
        uint32_t j = reverse_bits(i, bits);
        if (j > i) {
            complex_float_t temp = buffer[i];
            buffer[i] = buffer[j];
            buffer[j] = temp;
        }
    }

    /* Cooley-Tukey decimation-in-time stages */
    const float sign = inverse ? 1.0f : -1.0f;
    for (size_t len = 2; len <= n; len <<= 1) {
        const float angle = sign * 2.0f * (float)M_PI / (float)len;
        const complex_float_t wlen = {
            .real = cosf(angle),
            .imag = sinf(angle)
        };

        for (size_t i = 0; i < n; i += len) {
            complex_float_t w = { .real = 1.0f, .imag = 0.0f };
            const size_t half_len = len >> 1;

            for (size_t j = 0; j < half_len; j++) {
                const complex_float_t u = buffer[i + j];
                const complex_float_t v = {
                    .real = buffer[i + j + half_len].real * w.real - buffer[i + j + half_len].imag * w.imag,
                    .imag = buffer[i + j + half_len].real * w.imag + buffer[i + j + half_len].imag * w.real
                };

                buffer[i + j].real = u.real + v.real;
                buffer[i + j].imag = u.imag + v.imag;
                buffer[i + j + half_len].real = u.real - v.real;
                buffer[i + j + half_len].imag = u.imag - v.imag;

                /* w = w * wlen */
                const float next_w_real = w.real * wlen.real - w.imag * wlen.imag;
                const float next_w_imag = w.real * wlen.imag + w.imag * wlen.real;
                w.real = next_w_real;
                w.imag = next_w_imag;
            }
        }
    }

    /* Scale if inverse */
    if (inverse) {
        const float inv_n = 1.0f / (float)n;
        for (size_t i = 0; i < n; i++) {
            buffer[i].real *= inv_n;
            buffer[i].imag *= inv_n;
        }
    }

    return AEGIS_OK;
}

aegis_status_t aegis_dsp_compute_magnitudes(const complex_float_t *fft_data, float *magnitudes, size_t n) {
    if (fft_data == NULL || magnitudes == NULL || n == 0) {
        return AEGIS_ERR_NULL_PTR;
    }

    const size_t n_half = n >> 1;
    const float norm_factor = 2.0f / (float)n;

    /* DC Component (no x2 scaling) */
    magnitudes[0] = sqrtf(fft_data[0].real * fft_data[0].real + fft_data[0].imag * fft_data[0].imag) / (float)n;

    /* Positive frequency bins up to Nyquist */
    for (size_t i = 1; i < n_half; i++) {
        magnitudes[i] = sqrtf(fft_data[i].real * fft_data[i].real + fft_data[i].imag * fft_data[i].imag) * norm_factor;
    }

    return AEGIS_OK;
}

aegis_status_t aegis_dsp_find_dominant_peak(const float *magnitudes, size_t n_half, float fs,
                                            float *peak_freq, float *peak_mag) {
    if (magnitudes == NULL || peak_freq == NULL || peak_mag == NULL || n_half < 2) {
        return AEGIS_ERR_NULL_PTR;
    }

    /* Skip DC bin index 0 to avoid constant offsets */
    size_t max_bin = 1;
    float max_val = magnitudes[1];

    for (size_t i = 2; i < n_half; i++) {
        if (magnitudes[i] > max_val) {
            max_val = magnitudes[i];
            max_bin = i;
        }
    }

    /* Sub-bin peak refinement via parabolic interpolation */
    float delta = 0.0f;
    if (max_bin > 1 && max_bin < (n_half - 1)) {
        const float alpha = magnitudes[max_bin - 1];
        const float beta  = magnitudes[max_bin];
        const float gamma = magnitudes[max_bin + 1];
        const float denom = alpha - 2.0f * beta + gamma;
        if (fabsf(denom) > 1e-6f) {
            delta = 0.5f * (alpha - gamma) / denom;
        }
    }

    const float bin_resolution = fs / ((float)n_half * 2.0f);
    *peak_freq = ((float)max_bin + delta) * bin_resolution;
    *peak_mag = max_val;

    return AEGIS_OK;
}
