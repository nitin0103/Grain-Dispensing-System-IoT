#include "lcd_i2c.h"
#include "app_config.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdio.h>

#define LCD_BACKLIGHT 0x08
#define LCD_ENABLE    0x04
#define LCD_RS        0x01

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t dev;

static esp_err_t expander_write(uint8_t value)
{
    return i2c_master_transmit(dev, &value, 1, 100);
}
static esp_err_t pulse_enable(uint8_t value)
{
    esp_err_t e = expander_write(value | LCD_ENABLE | LCD_BACKLIGHT);
    if (e != ESP_OK) return e;
    vTaskDelay(pdMS_TO_TICKS(1));
    e = expander_write((value & ~LCD_ENABLE) | LCD_BACKLIGHT);
    vTaskDelay(pdMS_TO_TICKS(1));
    return e;
}
static esp_err_t write_nibble(uint8_t nibble, uint8_t mode)
{
    uint8_t v = (nibble & 0xF0) | mode | LCD_BACKLIGHT;
    return pulse_enable(v);
}
static esp_err_t send_byte(uint8_t value, uint8_t mode)
{
    esp_err_t e = write_nibble(value & 0xF0, mode);
    if (e != ESP_OK) return e;
    return write_nibble((uint8_t)(value << 4), mode);
}
static esp_err_t command(uint8_t c) { return send_byte(c, 0); }
static esp_err_t data(uint8_t d) { return send_byte(d, LCD_RS); }

esp_err_t lcd_init(void)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = LCD_SDA_GPIO,
        .scl_io_num = LCD_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };
    esp_err_t err = i2c_new_master_bus(&bus_cfg, &bus);
    if (err != ESP_OK) return err;

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = LCD_I2C_ADDRESS,
        .scl_speed_hz = 100000
    };
    err = i2c_master_bus_add_device(bus, &dev_cfg, &dev);
    if (err != ESP_OK) return err;

    vTaskDelay(pdMS_TO_TICKS(50));
    write_nibble(0x30, 0); vTaskDelay(pdMS_TO_TICKS(5));
    write_nibble(0x30, 0); vTaskDelay(pdMS_TO_TICKS(1));
    write_nibble(0x30, 0); vTaskDelay(pdMS_TO_TICKS(1));
    write_nibble(0x20, 0);
    command(0x28); /* 4-bit, 2-line */
    command(0x0C); /* display on, cursor off */
    command(0x06); /* increment cursor */
    command(0x01); /* clear */
    vTaskDelay(pdMS_TO_TICKS(3));
    return ESP_OK;
}

esp_err_t lcd_write_lines(const char *line1, const char *line2)
{
    char a[17] = {0}, b[17] = {0};
    if (line1) snprintf(a, sizeof(a), "%-16.16s", line1);
    if (line2) snprintf(b, sizeof(b), "%-16.16s", line2);
    esp_err_t err = command(0x80);
    for (int i = 0; i < 16 && err == ESP_OK; ++i) err = data((uint8_t)a[i]);
    if (err != ESP_OK) return err;
    err = command(0xC0);
    for (int i = 0; i < 16 && err == ESP_OK; ++i) err = data((uint8_t)b[i]);
    return err;
}
