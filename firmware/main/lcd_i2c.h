#pragma once
#include "esp_err.h"
esp_err_t lcd_init(void);
esp_err_t lcd_write_lines(const char *line1, const char *line2);
