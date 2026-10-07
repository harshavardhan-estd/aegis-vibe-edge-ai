/**
 * @file hal_accel_mpu6050.c
 * @brief Hardware I2C Driver for MPU6050 Accelerometer.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#include "hal/hal_accel.h"
#include "aegis_config.h"

#define MPU6050_ADDR          0x68
#define MPU6050_REG_PWR_MGMT_1 0x6B
#define MPU6050_REG_SMPLRT_DIV 0x19
#define MPU6050_REG_CONFIG     0x1A
#define MPU6050_REG_ACCEL_CFG  0x1C
#define MPU6050_REG_ACCEL_XOUT 0x3B

/* Scale factor for +/- 2g range (16384 LSB/g) */
#define MPU6050_ACCEL_SCALE_2G 16384.0f
#define GRAVITY_MSS            9.80665f

/* Weakly linked or simulated I2C functions when compiling for host vs ESP32 */
#if defined(ESP_PLATFORM) || defined(ARDUINO)
#include <Wire.h>

aegis_status_t hal_accel_mpu6050_hw_init(void) {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000); // 400kHz fast mode

    // Wake up MPU6050
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(MPU6050_REG_PWR_MGMT_1);
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) {
        return AEGIS_ERR_NOT_READY;
    }

    // Set sample rate divider (1kHz / (1 + 0) = 1000Hz)
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(MPU6050_REG_SMPLRT_DIV);
    Wire.write(0x00);
    Wire.endTransmission();

    // Set DLPF to 44Hz or 98Hz
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(MPU6050_REG_CONFIG);
    Wire.write(0x02);
    Wire.endTransmission();

    // Set Accel Config to +/- 2g
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(MPU6050_REG_ACCEL_CFG);
    Wire.write(0x00);
    Wire.endTransmission();

    return AEGIS_OK;
}
#endif
