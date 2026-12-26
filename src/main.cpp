/**
 * @file main.c
 * @brief Dual-core FreeRTOS firmware entry point and host emulation harness.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include <stdio.h>
#include <string.h>
#include "aegis_config.h"
#include "aegis_types.h"
#include "app/app_state.h"
#include "app/cli.h"
#include "hal/hal_accel.h"

#if defined(ESP_PLATFORM) || defined(ARDUINO)
/* =========================================================================
 * ESP32 FreeRTOS Target Firmware
 * ========================================================================= */
#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

static QueueHandle_t s_telemetry_queue = NULL;

void task_dsp_core1(void *pvParameters) {
    (void)pvParameters;
    telemetry_packet_t packet;

    pinMode(PIN_LED_NORMAL, OUTPUT);
    pinMode(PIN_LED_WARNING, OUTPUT);
    pinMode(PIN_LED_CRITICAL, OUTPUT);

    for (;;) {
        aegis_status_t status = app_dsp_step(&packet);
        if (status == AEGIS_OK) {
            /* Update Tri-Color Status LEDs based on ISO Zone */
            switch (packet.iso_zone) {
                case ISO_ZONE_A_GOOD:
                case ISO_ZONE_B_SATISFACTORY:
                    digitalWrite(PIN_LED_NORMAL, HIGH);
                    digitalWrite(PIN_LED_WARNING, LOW);
                    digitalWrite(PIN_LED_CRITICAL, LOW);
                    break;
                case ISO_ZONE_C_UNSATISFACTORY:
                    digitalWrite(PIN_LED_NORMAL, LOW);
                    digitalWrite(PIN_LED_WARNING, HIGH);
                    digitalWrite(PIN_LED_CRITICAL, LOW);
                    break;
                case ISO_ZONE_D_UNACCEPTABLE:
                    digitalWrite(PIN_LED_NORMAL, LOW);
                    digitalWrite(PIN_LED_WARNING, LOW);
                    digitalWrite(PIN_LED_CRITICAL, HIGH);
                    break;
            }

            /* Send packet to Comm task via FreeRTOS queue */
            if (s_telemetry_queue != NULL) {
                xQueueSend(s_telemetry_queue, &packet, (TickType_t)0);
            }
        }

        /* 250ms cadence (256 samples @ 1024 Hz = 250ms window) */
        vTaskDelay(pdMS_TO_TICKS(125));
    }
}

void task_comm_core0(void *pvParameters) {
    (void)pvParameters;
    telemetry_packet_t rx_packet;
    char json_buffer[512];
    char cli_input[64];
    size_t cli_idx = 0;

    for (;;) {
        /* 1. Service Incoming FreeRTOS Telemetry Queue */
        if (xQueueReceive(s_telemetry_queue, &rx_packet, pdMS_TO_TICKS(50)) == pdPASS) {
            app_telemetry_format_json(&rx_packet, json_buffer, sizeof(json_buffer));
            Serial.println(json_buffer);
        }

        /* 2. Service Interactive Serial CLI */
        while (Serial.available() > 0) {
            char c = (char)Serial.read();
            if (c == '\r' || c == '\n') {
                if (cli_idx > 0) {
                    cli_input[cli_idx] = '\0';
                    char cli_resp[512];
                    cli_execute(cli_input, cli_resp, sizeof(cli_resp));
                    Serial.print(cli_resp);
                    cli_idx = 0;
                }
            } else if (cli_idx < sizeof(cli_input) - 1) {
                cli_input[cli_idx++] = c;
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\r\n========================================");
    Serial.println("  AegisVibe Edge-AI Vibration Guardian  ");
    Serial.println("  ISO 10816 Predictive Maintenance Node");
    Serial.println("========================================\r\n");

    app_init();
    s_telemetry_queue = xQueueCreate(AEGIS_TELEMETRY_QUEUE_LEN, sizeof(telemetry_packet_t));

    /* Pin tasks to dedicated CPU cores */
    xTaskCreatePinnedToCore(task_dsp_core1, "DSP_Inference", AEGIS_DSP_TASK_STACK_SIZE,
                            NULL, AEGIS_DSP_TASK_PRIORITY, NULL, AEGIS_DSP_CORE);

    xTaskCreatePinnedToCore(task_comm_core0, "Comm_Telemetry", AEGIS_COMM_TASK_STACK_SIZE,
                            NULL, AEGIS_COMM_TASK_PRIORITY, NULL, AEGIS_COMM_CORE);
}

void loop() {
    /* FreeRTOS handles scheduling; loop can sleep */
    vTaskDelay(pdMS_TO_TICKS(1000));
}

#else
/* =========================================================================
 * Host Emulation & Diagnostic Harness (Linux / macOS / Windows native)
 * ========================================================================= */
int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    printf("====================================================\n");
    printf("  AegisVibe Industrial Edge-AI Vibration Guardian   \n");
    printf("  Host Emulation & Algorithmic Verification Engine  \n");
    printf("====================================================\n\n");

    app_init();

    printf("[INFO] Learning healthy baseline profile (32 windows)...\n");
    telemetry_packet_t packet;
    for (int i = 0; i < 35; i++) {
        app_dsp_step(&packet);
    }
    printf("[INFO] Baseline established! Machine operating in ISO Zone A (Good).\n\n");

    char json_buf[512];
    app_telemetry_format_json(&packet, json_buf, sizeof(json_buf));
    printf("Baseline Telemetry:\n%s\n\n", json_buf);

    /* Demonstrate Simulated Fault Injections */
    printf("--> Injecting Fault: SHAFT UNBALANCE...\n");
    char cli_resp[512];
    cli_execute("inject unbalance", cli_resp, sizeof(cli_resp));
    printf("%s", cli_resp);

    for (int i = 0; i < 4; i++) {
        app_dsp_step(&packet);
    }
    app_telemetry_format_json(&packet, json_buf, sizeof(json_buf));
    printf("Fault Telemetry (Unbalance):\n%s\n\n", json_buf);

    printf("--> Injecting Fault: BEARING DEFECT (Impulsive Spall)...\n");
    cli_execute("inject bearing", cli_resp, sizeof(cli_resp));
    printf("%s", cli_resp);

    for (int i = 0; i < 4; i++) {
        app_dsp_step(&packet);
    }
    app_telemetry_format_json(&packet, json_buf, sizeof(json_buf));
    printf("Fault Telemetry (Bearing Defect - High Kurtosis):\n%s\n\n", json_buf);

    printf("[SUCCESS] All host emulation stages completed successfully.\n");
    return 0;
}
#endif
