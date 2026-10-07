/**
 * @file app_state.h
 * @brief Application state machine, FreeRTOS task coordinators, and IPC.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#ifndef APP_STATE_H
#define APP_STATE_H

#include <stddef.h>
#include "aegis_types.h"
#include "aegis_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Top-Level System States.
 */
typedef enum {
    STATE_INIT           = 0,
    STATE_CALIBRATING    = 1,
    STATE_NORMAL_DUTY    = 2,
    STATE_WARNING_ALERT  = 3,
    STATE_CRITICAL_TRIP  = 4
} app_state_t;

/**
 * @brief Initializes all system modules, state machines, queues, and peripherals.
 *
 * @return aegis_status_t AEGIS_OK on success.
 */
aegis_status_t app_init(void);

/**
 * @brief Single iteration step for the DSP & Edge-AI processing pipeline.
 *
 * Designed to be executed inside a FreeRTOS task or host simulation loop.
 *
 * @param[out] packet Destination telemetry packet populated with latest inference.
 * @return aegis_status_t AEGIS_OK on success.
 */
aegis_status_t app_dsp_step(telemetry_packet_t *packet);

/**
 * @brief Formats a telemetry packet into standard JSON string for MQTT/Serial.
 *
 * @param[in]  packet Destination telemetry packet.
 * @param[out] buffer Destination character buffer.
 * @param[in]  max_len Maximum buffer length.
 * @return int Number of characters written.
 */
int app_telemetry_format_json(const telemetry_packet_t *packet, char *buffer, size_t max_len);

/**
 * @brief Manually triggers a change in operational mode.
 *
 * @param[in] mode New mode (Monitoring, Baseline learning, Fault injection).
 */
void app_set_mode(aegis_mode_t mode);

/**
 * @brief Returns current operational mode.
 */
aegis_mode_t app_get_mode(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_STATE_H */
