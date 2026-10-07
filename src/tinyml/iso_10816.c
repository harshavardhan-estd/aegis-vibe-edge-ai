/**
 * @file iso_10816.c
 * @brief ISO 10816-3 vibration severity implementation.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "tinyml/iso_10816.h"

iso_zone_t iso10816_classify_zone(float rms_velocity_mms) {
    if (rms_velocity_mms < ISO_ZONE_A_MAX_RMS) {
        return ISO_ZONE_A_GOOD;
    } else if (rms_velocity_mms < ISO_ZONE_B_MAX_RMS) {
        return ISO_ZONE_B_SATISFACTORY;
    } else if (rms_velocity_mms < ISO_ZONE_C_MAX_RMS) {
        return ISO_ZONE_C_UNSATISFACTORY;
    } else {
        return ISO_ZONE_D_UNACCEPTABLE;
    }
}

const char* iso10816_zone_to_string(iso_zone_t zone) {
    switch (zone) {
        case ISO_ZONE_A_GOOD:           return "ZONE A: GOOD (Optimal Condition)";
        case ISO_ZONE_B_SATISFACTORY:   return "ZONE B: SATISFACTORY (Continuous Operation)";
        case ISO_ZONE_C_UNSATISFACTORY: return "ZONE C: ALERT (Unsatisfactory / Scheduled Service)";
        case ISO_ZONE_D_UNACCEPTABLE:   return "ZONE D: CRITICAL (Damage Hazard / Immediate Trip)";
        default:                        return "ZONE UNKNOWN";
    }
}

const char* iso10816_get_action_recommendation(iso_zone_t zone) {
    switch (zone) {
        case ISO_ZONE_A_GOOD:
            return "No maintenance action required. Machine running within ideal tolerance.";
        case ISO_ZONE_B_SATISFACTORY:
            return "Standard periodic monitoring. Machine healthy for long-term production.";
        case ISO_ZONE_C_UNSATISFACTORY:
            return "Schedule non-urgent inspection at next planned turnaround window.";
        case ISO_ZONE_D_UNACCEPTABLE:
            return "TRIGGER INTERLOCK SHUTDOWN: Risk of catastrophic mechanical failure.";
        default:
            return "Inspect sensor mounting and wiring integrity.";
    }
}
