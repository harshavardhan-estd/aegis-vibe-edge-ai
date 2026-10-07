/**
 * @file cli.c
 * @brief Interactive diagnostic console parser for serial control and fault injection.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "app/cli.h"
#include "app/app_state.h"
#include "hal/hal_accel.h"
#include "tinyml/iso_10816.h"
#include "tinyml/anomaly_detector.h"
#include <stdio.h>
#include <string.h>

aegis_status_t cli_execute(const char *cmd_line, char *output, size_t max_len) {
    if (cmd_line == NULL || output == NULL || max_len == 0) {
        return AEGIS_ERR_NULL_PTR;
    }

    /* Skip leading whitespace */
    while (*cmd_line == ' ' || *cmd_line == '\t') {
        cmd_line++;
    }

    if (strncmp(cmd_line, "help", 4) == 0) {
        snprintf(output, max_len,
            "=== AegisVibe Edge-AI Diagnostic CLI ===\r\n"
            "  help                           - Show this help menu\r\n"
            "  status                         - Print current machine status\r\n"
            "  inject <fault>                 - Inject fault: none, unbalance, misalign, looseness, bearing\r\n"
            "  calibrate                      - Re-trigger baseline learning\r\n"
            "  metrics                        - Output full JSON telemetry snapshot\r\n");
    } else if (strncmp(cmd_line, "status", 6) == 0) {
        telemetry_packet_t pkt;
        app_dsp_step(&pkt);
        snprintf(output, max_len,
            "MACHINE HEALTH STATUS:\r\n"
            "  ISO Severity : %s\r\n"
            "  Diagnosed    : %s\r\n"
            "  Anomaly Index: %.1f%%\r\n"
            "  Vibration RMS: %.3f mm/s\r\n"
            "  Kurtosis     : %.2f (Normal ~ 3.0)\r\n"
            "  Dominant Freq: %.1f Hz\r\n",
            iso10816_zone_to_string(pkt.iso_zone),
            anomaly_detector_fault_to_string(pkt.detected_fault),
            pkt.anomaly_score * 100.0f,
            pkt.features.rms,
            pkt.features.kurtosis,
            pkt.features.dominant_freq_hz);
    } else if (strncmp(cmd_line, "inject", 6) == 0) {
        const char *arg = cmd_line + 6;
        while (*arg == ' ') arg++;

        if (strncmp(arg, "none", 4) == 0) {
            hal_accel_inject_fault(FAULT_NONE);
            app_set_mode(MODE_MONITORING);
            snprintf(output, max_len, "OK: Cleared fault injections. Operating in normal baseline.\r\n");
        } else if (strncmp(arg, "unbalance", 9) == 0) {
            hal_accel_inject_fault(FAULT_SHAFT_UNBALANCE);
            app_set_mode(MODE_FAULT_INJECTION);
            snprintf(output, max_len, "OK: Injected SHAFT UNBALANCE (High 1X rotational vibration).\r\n");
        } else if (strncmp(arg, "misalign", 8) == 0) {
            hal_accel_inject_fault(FAULT_MISALIGNMENT);
            app_set_mode(MODE_FAULT_INJECTION);
            snprintf(output, max_len, "OK: Injected SHAFT MISALIGNMENT (High 2X harmonic vibration).\r\n");
        } else if (strncmp(arg, "looseness", 9) == 0) {
            hal_accel_inject_fault(FAULT_MECHANICAL_LOOSENESS);
            app_set_mode(MODE_FAULT_INJECTION);
            snprintf(output, max_len, "OK: Injected MECHANICAL LOOSENESS (Sub-synchronous & multiple harmonics).\r\n");
        } else if (strncmp(arg, "bearing", 7) == 0) {
            hal_accel_inject_fault(FAULT_BEARING_DEFECT);
            app_set_mode(MODE_FAULT_INJECTION);
            snprintf(output, max_len, "OK: Injected BEARING RACEWAY DEFECT (High kurtosis shock impacts).\r\n");
        } else {
            snprintf(output, max_len, "ERR: Unknown fault type. Options: none, unbalance, misalign, looseness, bearing\r\n");
        }
    } else if (strncmp(cmd_line, "calibrate", 9) == 0) {
        app_set_mode(MODE_LEARNING_BASELINE);
        hal_accel_inject_fault(FAULT_NONE);
        snprintf(output, max_len, "OK: Initiated baseline learning mode (acquiring 32 healthy windows).\r\n");
    } else if (strncmp(cmd_line, "metrics", 7) == 0) {
        telemetry_packet_t pkt;
        app_dsp_step(&pkt);
        app_telemetry_format_json(&pkt, output, max_len);
        size_t len = strlen(output);
        if (len + 2 < max_len) {
            strcat(output, "\r\n");
        }
    } else {
        snprintf(output, max_len, "ERR: Unknown command '%s'. Type 'help' for command list.\r\n", cmd_line);
    }

    return AEGIS_OK;
}
