/**
 * @file test_features.c
 * @brief Unit tests for RMS, Kurtosis, Crest Factor, and Statistical Metrics.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "unity/unity.h"
#include "dsp/aegis_features.h"
#include <stdio.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static int s_tests_run = 0;
static int s_tests_passed = 0;

void test_rms_sine_wave(void) {
    s_tests_run++;
    const size_t n = 1000;
    const float amp = 2.0f;
    float samples[1000];

    for (size_t i = 0; i < n; i++) {
        samples[i] = amp * sinf(2.0f * (float)M_PI * (float)i / 100.0f);
    }

    vibration_features_t f;
    aegis_status_t status = aegis_features_extract_time_domain(samples, n, &f);
    TEST_ASSERT_EQUAL_INT(AEGIS_OK, status);

    /* Theoretical RMS of sine with amplitude A is A / sqrt(2) ~ 1.4142 */
    const float expected_rms = amp / sqrtf(2.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, expected_rms, f.rms);

    /* Peak to peak should be 2 * amp = 4.0 */
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 2.0f * amp, f.peak_to_peak);

    s_tests_passed++;
    printf("PASS: test_rms_sine_wave (Expected: %.3f, Actual: %.3f)\n", expected_rms, f.rms);
}

void test_kurtosis_detects_impulse_spikes(void) {
    s_tests_run++;
    const size_t n = 500;
    float samples[500];

    /* Flat baseline with single massive shock impulse */
    for (size_t i = 0; i < n; i++) {
        samples[i] = 0.1f * sinf((float)i);
    }
    samples[250] = 12.0f; /* Severe shock pulse */

    vibration_features_t f;
    aegis_status_t status = aegis_features_extract_time_domain(samples, n, &f);
    TEST_ASSERT_EQUAL_INT(AEGIS_OK, status);

    /* Kurtosis should jump significantly (> 15.0) for impulsive spall shocks */
    TEST_ASSERT_TRUE(f.kurtosis > 15.0f);
    TEST_ASSERT_TRUE(f.crest_factor > 8.0f);

    s_tests_passed++;
    printf("PASS: test_kurtosis_detects_impulse_spikes (Kurtosis: %.2f, Crest: %.2f)\n", f.kurtosis, f.crest_factor);
}

int main(void) {
    printf("--- Running AegisVibe Feature Extraction Tests ---\n");
    test_rms_sine_wave();
    test_kurtosis_detects_impulse_spikes();
    printf("Results: %d/%d passed.\n\n", s_tests_passed, s_tests_run);
    return (s_tests_passed == s_tests_run) ? 0 : 1;
}
