#pragma once

#include "driver/gpio.h"

/* Wi-Fi credentials: replace before building. Keep real credentials out of GitHub. */
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"

/* Pins supplied in the project description. */
#define HX711_DOUT_GPIO GPIO_NUM_5
#define HX711_SCK_GPIO  GPIO_NUM_18
#define SERVO_GPIO      GPIO_NUM_4

/* Assumption: common ESP32 I2C pins. Confirm your physical wiring. */
#define LCD_SDA_GPIO    GPIO_NUM_21
#define LCD_SCL_GPIO    GPIO_NUM_22
#define LCD_I2C_ADDRESS 0x27

/* Calibration placeholder only. Replace after calibration.
 * grams = (raw - tare_raw) / HX711_COUNTS_PER_GRAM
 */
#define HX711_COUNTS_PER_GRAM  1000.0f

#define SERVO_CLOSED_DEG 0
#define SERVO_OPEN_DEG   90
#define SERVO_MIN_PULSE_US 500
#define SERVO_MAX_PULSE_US 2500

#define WEIGHT_SAMPLE_PERIOD_MS 100
#define DISPENSE_TIMEOUT_MS    60000
#define WEIGHT_AVERAGE_SAMPLES 5
