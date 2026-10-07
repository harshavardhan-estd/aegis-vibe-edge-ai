/**
 * @file hal_accel.h
 * @brief Hardware Abstraction Layer for 3-Axis Accelerometer & Vibration Sensor.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#ifndef HAL_ACCEL_H
#define HAL_ACCEL_H

#include <stdint.h>
#include <stddef.h>
#include "aegis_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the accelerometer hardware or synthetic generator.
 *
 * @param[in] sampling_rate_hz Desired sampling rate in Hz (e.g., 1024).
 * @return aegis_status_t AEGIS_OK on success.
 */
aegis_status_t hal_accel_init(uint32_t sampling_rate_hz);

/**
 * @brief Reads a contiguous block of vibration samples (blocking or DMA-backed).
 *
 * @param[out] buffer Destination buffer for vibration samples in g or mm/s.
 * @param[in]  count  Number of samples to read.
 * @return aegis_status_t AEGIS_OK on success.
 */
aegis_status_t hal_accel_read_block(float *buffer, size_t count);

/**
 * @brief Injects synthetic mechanical fault profile (bench testing & Wokwi simulation).
 *
 * @param[in] fault Desired fault profile to inject.
 * @return aegis_status_t AEGIS_OK on success.
 */
aegis_status_t hal_accel_inject_fault(fault_type_t fault);

/**
 * @brief Returns the currently active injected fault type.
 *
 * @return fault_type_t Current fault.
 */
fault_type_t hal_accel_get_injected_fault(void);

#ifdef __cplusplus
}
#endif

#endif /* HAL_ACCEL_H */
