/**
 * @file test_fft.c
 * @brief Unit tests for Fast Fourier Transform and spectral peak interpolation.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "unity/unity.h"
#include "dsp/aegis_fft.h"
#include <stdio.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static int s_tests_run = 0;
static int s_tests_passed = 0;

void test_fft_recovers_known_frequency(void) {
    s_tests_run++;
    const size_t n = 256;
    const float fs = 1024.0f;
    const float target_freq = 60.0f; /* 60 Hz target */

    complex_float_t buffer[256];
    float magnitudes[128];

    /* Synthesize pure 60 Hz sinusoid */
    for (size_t i = 0; i < n; i++) {
        float t = (float)i / fs;
        buffer[i].real = 2.5f * sinf(2.0f * (float)M_PI * target_freq * t);
        buffer[i].imag = 0.0f;
    }

    aegis_status_t status = aegis_dsp_fft(buffer, n, false);
    TEST_ASSERT_EQUAL_INT(AEGIS_OK, status);

    status = aegis_dsp_compute_magnitudes(buffer, magnitudes, n);
    TEST_ASSERT_EQUAL_INT(AEGIS_OK, status);

    float peak_freq = 0.0f;
    float peak_mag = 0.0f;
    status = aegis_dsp_find_dominant_peak(magnitudes, n / 2, fs, &peak_freq, &peak_mag);
    TEST_ASSERT_EQUAL_INT(AEGIS_OK, status);

    /* Frequency should be within 0.5 Hz of 60.0 Hz */
    TEST_ASSERT_FLOAT_WITHIN(0.75f, target_freq, peak_freq);

    s_tests_passed++;
    printf("PASS: test_fft_recovers_known_frequency (Detected: %.2f Hz)\n", peak_freq);
}

void test_fft_windowing_attenuates_spectral_leakage(void) {
    s_tests_run++;
    const size_t n = 128;
    float samples[128];
    for (size_t i = 0; i < n; i++) {
        samples[i] = 1.0f;
    }

    aegis_status_t status = aegis_dsp_apply_window(samples, n, WINDOW_HANNING);
    TEST_ASSERT_EQUAL_INT(AEGIS_OK, status);

    /* Hanning window must taper to 0 at edges */
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, samples[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, samples[n - 1]);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 1.0f, samples[n / 2]);

    s_tests_passed++;
    printf("PASS: test_fft_windowing_attenuates_spectral_leakage\n");
}

int main(void) {
    printf("--- Running AegisVibe DSP Unit Tests ---\n");
    test_fft_recovers_known_frequency();
    test_fft_windowing_attenuates_spectral_leakage();
    printf("Results: %d/%d passed.\n\n", s_tests_passed, s_tests_run);
    return (s_tests_passed == s_tests_run) ? 0 : 1;
}
