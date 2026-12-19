#include "hx711.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

static gpio_num_t s_dout, s_sck;

esp_err_t hx711_init(gpio_num_t dout, gpio_num_t sck)
{
    s_dout = dout;
    s_sck = sck;
    gpio_config_t out = {
        .pin_bit_mask = 1ULL << s_sck,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    esp_err_t err = gpio_config(&out);
    if (err != ESP_OK) return err;

    gpio_config_t in = {
        .pin_bit_mask = 1ULL << s_dout,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    err = gpio_config(&in);
    gpio_set_level(s_sck, 0);
    return err;
}

esp_err_t hx711_read_raw(int32_t *value, uint32_t timeout_ms)
{
    if (!value) return ESP_ERR_INVALID_ARG;
    int64_t start = esp_timer_get_time();
    while (gpio_get_level(s_dout) != 0) {
        if ((esp_timer_get_time() - start) > (int64_t)timeout_ms * 1000)
            return ESP_ERR_TIMEOUT;
        vTaskDelay(pdMS_TO_TICKS(1));
    }

    uint32_t data = 0;
    taskENTER_CRITICAL(NULL);
    for (int i = 0; i < 24; ++i) {
        gpio_set_level(s_sck, 1);
        esp_rom_delay_us(1);
        data = (data << 1) | (uint32_t)gpio_get_level(s_dout);
        gpio_set_level(s_sck, 0);
        esp_rom_delay_us(1);
    }
    /* 25th pulse selects channel A, gain 128 for the next conversion. */
    gpio_set_level(s_sck, 1);
    esp_rom_delay_us(1);
    gpio_set_level(s_sck, 0);
    esp_rom_delay_us(1);
    taskEXIT_CRITICAL(NULL);

    if (data & 0x800000U) data |= 0xFF000000U;
    *value = (int32_t)data;
    return ESP_OK;
}

esp_err_t hx711_read_average(int32_t *value, unsigned samples)
{
    if (!value || samples == 0) return ESP_ERR_INVALID_ARG;
    int64_t sum = 0;
    for (unsigned i = 0; i < samples; ++i) {
        int32_t reading;
        esp_err_t err = hx711_read_raw(&reading, 1500);
        if (err != ESP_OK) return err;
        sum += reading;
    }
    *value = (int32_t)(sum / (int64_t)samples);
    return ESP_OK;
}
