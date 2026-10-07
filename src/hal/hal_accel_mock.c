/**
 * @file hal_accel_mock.c
 * @brief Synthetic industrial vibration waveform generator for simulation & testing.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "hal/hal_accel.h"
#include "aegis_config.h"
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static uint32_t s_sample_rate = AEGIS_SAMPLING_RATE_HZ;
static fault_type_t s_active_fault = FAULT_NONE;
static uint32_t s_sample_counter = 0;

/* Simple pseudo-random Gaussian noise generator (Box-Muller) */
static float generate_gaussian_noise(float std_dev) {
    float u1 = ((float)rand() + 1.0f) / ((float)RAND_MAX + 1.0f);
    float u2 = ((float)rand() + 1.0f) / ((float)RAND_MAX + 1.0f);
    float z0 = sqrtf(-2.0f * logf(u1)) * cosf(2.0f * (float)M_PI * u2);
    return z0 * std_dev;
}

aegis_status_t hal_accel_init(uint32_t sampling_rate_hz) {
    s_sample_rate = (sampling_rate_hz > 0) ? sampling_rate_hz : AEGIS_SAMPLING_RATE_HZ;
    s_active_fault = FAULT_NONE;
    s_sample_counter = 0;
    return AEGIS_OK;
}

aegis_status_t hal_accel_inject_fault(fault_type_t fault) {
    s_active_fault = fault;
    return AEGIS_OK;
}

fault_type_t hal_accel_get_injected_fault(void) {
    return s_active_fault;
}

aegis_status_t hal_accel_read_block(float *buffer, size_t count) {
    if (buffer == NULL || count == 0) {
        return AEGIS_ERR_NULL_PTR;
    }

    const float f_1x = AEGIS_FUNDAMENTAL_FREQ_HZ; /* 30 Hz nominal motor speed */
    const float dt = 1.0f / (float)s_sample_rate;

    for (size_t i = 0; i < count; i++) {
        const float t = (float)(s_sample_counter + i) * dt;
        float signal = 0.0f;

        switch (s_active_fault) {
            case FAULT_NONE:
                /* Healthy motor: Low 30 Hz baseline (~0.7 mm/s) + mild noise */
                signal = 0.70f * sinf(2.0f * (float)M_PI * f_1x * t)
                       + 0.15f * sinf(2.0f * (float)M_PI * (2.0f * f_1x) * t)
                       + generate_gaussian_noise(0.10f);
                break;

            case FAULT_SHAFT_UNBALANCE:
                /* Severe 1X rotational unbalance (pushes RMS > 5.0 mm/s) */
                signal = 5.20f * sinf(2.0f * (float)M_PI * f_1x * t)
                       + 0.30f * sinf(2.0f * (float)M_PI * (2.0f * f_1x) * t)
                       + generate_gaussian_noise(0.20f);
                break;

            case FAULT_MISALIGNMENT:
                /* Strong 2X harmonic (60 Hz) comparable or higher than 1X */
                signal = 2.00f * sinf(2.0f * (float)M_PI * f_1x * t)
                       + 3.80f * sinf(2.0f * (float)M_PI * (2.0f * f_1x) * t + 0.8f)
                       + generate_gaussian_noise(0.25f);
                break;

            case FAULT_MECHANICAL_LOOSENESS:
                /* Fractional sub-harmonic (15 Hz) + rich multi-harmonic content */
                signal = 1.80f * sinf(2.0f * (float)M_PI * (0.5f * f_1x) * t)
                       + 2.50f * sinf(2.0f * (float)M_PI * f_1x * t)
                       + 2.20f * sinf(2.0f * (float)M_PI * (2.0f * f_1x) * t)
                       + 1.60f * sinf(2.0f * (float)M_PI * (3.0f * f_1x) * t)
                       + generate_gaussian_noise(0.40f);
                break;

            case FAULT_BEARING_DEFECT: {
                /* High Kurtosis Shock Pulses: Decaying exponential shock waves at BPFO (~105 Hz) */
                const float bpfo = 3.5f * f_1x; /* 105 Hz bearing pass frequency outer */
                const float carrier = 0.80f * sinf(2.0f * (float)M_PI * f_1x * t);
                
                /* Pulse trigger every (1 / bpfo) seconds */
                float impact = 0.0f;
                float phase = fmodf(t * bpfo, 1.0f);
                if (phase < 0.12f) {
                    /* High frequency resonant ringing decaying exponentially */
                    float ring_t = phase / bpfo;
                    impact = 7.5f * expf(-500.0f * ring_t) * sinf(2.0f * (float)M_PI * 320.0f * ring_t);
                }
                signal = carrier + impact + generate_gaussian_noise(0.15f);
                break;
            }

            default:
                signal = 0.5f * sinf(2.0f * (float)M_PI * f_1x * t);
                break;
        }

        buffer[i] = signal;
    }

    s_sample_counter += (uint32_t)count;
    return AEGIS_OK;
}
