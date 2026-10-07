/**
 * @file aegis_features.c
 * @brief High-precision feature extraction for industrial vibration analysis.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "dsp/aegis_features.h"
#include "dsp/aegis_fft.h"
#include <math.h>

#define EPSILON 1e-7f

aegis_status_t aegis_features_extract_time_domain(const float *samples, size_t n,
                                                  vibration_features_t *features) {
    if (samples == NULL || features == NULL || n == 0) {
        return AEGIS_ERR_NULL_PTR;
    }

    float sum = 0.0f;
    float sum_sq = 0.0f;
    float min_val = samples[0];
    float max_val = samples[0];

    for (size_t i = 0; i < n; i++) {
        const float val = samples[i];
        sum += val;
        sum_sq += val * val;
        if (val < min_val) min_val = val;
        if (val > max_val) max_val = val;
    }

    const float mean = sum / (float)n;
    const float rms = sqrtf(sum_sq / (float)n);
    const float peak_to_peak = max_val - min_val;
    const float peak_abs = fmaxf(fabsf(max_val), fabsf(min_val));

    /* Second pass: Variance, Skewness, Kurtosis centered around mean */
    float m2 = 0.0f;
    float m3 = 0.0f;
    float m4 = 0.0f;

    for (size_t i = 0; i < n; i++) {
        const float diff = samples[i] - mean;
        const float diff2 = diff * diff;
        m2 += diff2;
        m3 += diff2 * diff;
        m4 += diff2 * diff2;
    }

    const float variance = m2 / (float)n;
    const float std_dev = sqrtf(variance);

    float skewness = 0.0f;
    float kurtosis = 3.0f; /* Normal baseline */

    if (std_dev > EPSILON) {
        const float s3 = std_dev * std_dev * std_dev;
        const float s4 = variance * variance;
        skewness = (m3 / (float)n) / s3;
        kurtosis = (m4 / (float)n) / s4;
    }

    float crest_factor = 1.0f;
    if (rms > EPSILON) {
        crest_factor = peak_abs / rms;
    }

    /* Assign calculated features */
    features->rms = rms;
    features->peak_to_peak = peak_to_peak;
    features->crest_factor = crest_factor;
    features->kurtosis = kurtosis;
    features->skewness = skewness;
    features->variance = variance;

    return AEGIS_OK;
}

aegis_status_t aegis_features_extract_frequency_domain(const float *magnitudes, size_t n_half,
                                                       float fs, float rpm,
                                                       vibration_features_t *features) {
    if (magnitudes == NULL || features == NULL || n_half < 2) {
        return AEGIS_ERR_NULL_PTR;
    }

    /* Find dominant peak */
    float dom_freq = 0.0f;
    float dom_mag = 0.0f;
    aegis_dsp_find_dominant_peak(magnitudes, n_half, fs, &dom_freq, &dom_mag);

    features->dominant_freq_hz = dom_freq;
    features->dominant_magnitude = dom_mag;

    /* Frequency resolution per bin */
    const float bin_hz = fs / ((float)n_half * 2.0f);
    const float f_1x = rpm / 60.0f; /* Fundamental shaft frequency */
    const float f_2x = 2.0f * f_1x; /* 2X harmonic */

    float total_power = 0.0f;
    float sub_1x_pwr = 0.0f;
    float fund_1x_pwr = 0.0f;
    float harm_2x_pwr = 0.0f;
    float high_bearing_pwr = 0.0f;

    /* Band boundaries with +/- tolerance */
    const float tol_1x = 2.5f; /* +/- 2.5 Hz band */
    const float high_bearing_start = 5.0f * f_1x; /* Frequencies > 5X */

    for (size_t i = 1; i < n_half; i++) {
        const float freq = (float)i * bin_hz;
        const float pwr = magnitudes[i] * magnitudes[i];
        total_power += pwr;

        if (freq < (f_1x - tol_1x)) {
            sub_1x_pwr += pwr;
        } else if (freq >= (f_1x - tol_1x) && freq <= (f_1x + tol_1x)) {
            fund_1x_pwr += pwr;
        } else if (freq >= (f_2x - tol_1x) && freq <= (f_2x + tol_1x)) {
            harm_2x_pwr += pwr;
        }

        if (freq >= high_bearing_start && freq <= (fs * 0.45f)) {
            high_bearing_pwr += pwr;
        }
    }

    features->total_spectral_power = total_power;
    features->band_sub_1x_energy = sub_1x_pwr;
    features->band_1x_energy = fund_1x_pwr;
    features->band_2x_harmonic = harm_2x_pwr;
    features->band_high_bearing = high_bearing_pwr;

    return AEGIS_OK;
}
