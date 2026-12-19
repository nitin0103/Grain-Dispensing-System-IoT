#pragma once
#include <stdint.h>
#include "esp_err.h"
#include "driver/gpio.h"

esp_err_t hx711_init(gpio_num_t dout, gpio_num_t sck);
esp_err_t hx711_read_raw(int32_t *value, uint32_t timeout_ms);
esp_err_t hx711_read_average(int32_t *value, unsigned samples);
