/**
 * @file test_anomaly.c
 * @brief Unit tests for ISO 10816 and TinyML Anomaly Classifier.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "unity/unity.h"
#include "tinyml/iso_10816.h"
#include "tinyml/anomaly_detector.h"
#include <stdio.h>

static int s_tests_run = 0;
static int s_tests_passed = 0;

void test_iso_10816_zones(void) {
    s_tests_run++;

    TEST_ASSERT_EQUAL_INT(ISO_ZONE_A_GOOD,           iso10816_classify_zone(0.95f));
    TEST_ASSERT_EQUAL_INT(ISO_ZONE_B_SATISFACTORY,   iso10816_classify_zone(2.10f));
    TEST_ASSERT_EQUAL_INT(ISO_ZONE_C_UNSATISFACTORY, iso10816_classify_zone(3.40f));
    TEST_ASSERT_EQUAL_INT(ISO_ZONE_D_UNACCEPTABLE,   iso10816_classify_zone(5.80f));

    s_tests_passed++;
    printf("PASS: test_iso_10816_zones (All boundary thresholds confirmed)\n");
}

void test_anomaly_detector_bearing_classification(void) {
    s_tests_run++;
    anomaly_detector_t detector;
    anomaly_detector_init(&detector);

    vibration_features_t f = {
        .rms = 2.9f,
        .kurtosis = 6.2f,             /* Elevated Kurtosis */
        .crest_factor = 4.8f,         /* Elevated Crest Factor */
        .band_high_bearing = 3.5f,    /* Elevated Bearing Band Energy */
        .total_spectral_power = 6.0f,
        .dominant_freq_hz = 105.0f
    };

    float score = 0.0f;
    fault_type_t fault = FAULT_NONE;
    aegis_status_t status = anomaly_detector_process(&detector, &f, MODE_MONITORING, &score, &fault);
    TEST_ASSERT_EQUAL_INT(AEGIS_OK, status);

    TEST_ASSERT_EQUAL_INT(FAULT_BEARING_DEFECT, fault);
    TEST_ASSERT_TRUE(score > 0.40f);

    s_tests_passed++;
    printf("PASS: test_anomaly_detector_bearing_classification (Score: %.2f, Fault: %s)\n",
           score, anomaly_detector_fault_to_string(fault));
}

int main(void) {
    printf("--- Running AegisVibe Anomaly Detector Tests ---\n");
    test_iso_10816_zones();
    test_anomaly_detector_bearing_classification();
    printf("Results: %d/%d passed.\n\n", s_tests_passed, s_tests_run);
    return (s_tests_passed == s_tests_run) ? 0 : 1;
}
