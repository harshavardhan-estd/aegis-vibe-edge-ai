/**
 * @file iso_10816.h
 * @brief ISO 10816-3 Mechanical Vibration Severity Evaluator.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#ifndef ISO_10816_H
#define ISO_10816_H

#include "aegis_types.h"
#include "aegis_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Classifies vibration RMS velocity into ISO 10816-3 severity zones.
 *
 * @param[in] rms_velocity_mms RMS vibration velocity in mm/s.
 * @return iso_zone_t Evaluated ISO zone (A, B, C, or D).
 */
iso_zone_t iso10816_classify_zone(float rms_velocity_mms);

/**
 * @brief Returns descriptive text for an ISO severity zone.
 *
 * @param[in] zone ISO severity zone enum.
 * @return const char* String description.
 */
const char* iso10816_zone_to_string(iso_zone_t zone);

/**
 * @brief Returns recommended maintenance action string for an ISO severity zone.
 *
 * @param[in] zone ISO severity zone enum.
 * @return const char* Maintenance action guidance.
 */
const char* iso10816_get_action_recommendation(iso_zone_t zone);

#ifdef __cplusplus
}
#endif

#endif /* ISO_10816_H */
