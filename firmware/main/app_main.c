#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_http_server.h"
#include "cJSON.h"

#include "app_config.h"
#include "hx711.h"
#include "servo.h"
#include "lcd_i2c.h"

static const char *TAG = "grain_dispenser";
static httpd_handle_t server;
static volatile float g_weight_g = 0.0f;
static volatile float g_target_g = 0.0f;
static volatile bool g_dispensing = false;
static volatile bool g_sensor_ok = false;
static int32_t g_tare_raw = 0;
static int64_t g_dispense_start_ms = 0;

extern const uint8_t index_html_start[] asm("_binary_www_index_html_start");
extern const uint8_t index_html_end[]   asm("_binary_www_index_html_end");
extern const uint8_t style_css_start[] asm("_binary_www_style_css_start");
extern const uint8_t style_css_end[]   asm("_binary_www_style_css_end");
extern const uint8_t script_js_start[] asm("_binary_www_script_js_start");
extern const uint8_t script_js_end[]   asm("_binary_www_script_js_end");

static esp_err_t send_embedded(httpd_req_t *req, const uint8_t *start,
                               const uint8_t *end, const char *type)
{
    httpd_resp_set_type(req, type);
    return httpd_resp_send(req, (const char *)start, end - start);
}
static esp_err_t root_get(httpd_req_t *req)
{ return send_embedded(req, index_html_start, index_html_end, "text/html"); }
static esp_err_t css_get(httpd_req_t *req)
{ return send_embedded(req, style_css_start, style_css_end, "text/css"); }
static esp_err_t js_get(httpd_req_t *req)
{ return send_embedded(req, script_js_start, script_js_end, "application/javascript"); }

static esp_err_t status_get(httpd_req_t *req)
{
    cJSON *root = cJSON_CreateObject();
    if (!root) return ESP_ERR_NO_MEM;
    cJSON_AddNumberToObject(root, "weight_g", g_weight_g);
    cJSON_AddNumberToObject(root, "target_g", g_target_g);
    cJSON_AddBoolToObject(root, "dispensing", g_dispensing);
    cJSON_AddBoolToObject(root, "sensor_ok", g_sensor_ok);
    char *json = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (!json) return ESP_ERR_NO_MEM;
    httpd_resp_set_type(req, "application/json");
    esp_err_t err = httpd_resp_sendstr(req, json);
    free(json);
    return err;
}

static esp_err_t receive_body(httpd_req_t *req, char *buf, size_t cap)
{
    if (req->content_len <= 0 || req->content_len >= (int)cap)
        return ESP_ERR_INVALID_SIZE;
    int received = 0;
    while (received < req->content_len) {
        int n = httpd_req_recv(req, buf + received, req->content_len - received);
        if (n <= 0) return ESP_FAIL;
        received += n;
    }
    buf[received] = '\0';
    return ESP_OK;
}

static esp_err_t dispense_post(httpd_req_t *req)
{
    char body[128];
    if (receive_body(req, body, sizeof(body)) != ESP_OK) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid request body");
        return ESP_FAIL;
    }
    cJSON *json = cJSON_Parse(body);
    cJSON *target = json ? cJSON_GetObjectItem(json, "target_g") : NULL;
    if (!cJSON_IsNumber(target) || target->valuedouble <= 0 || target->valuedouble > 50000) {
        if (json) cJSON_Delete(json);
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "target_g must be between 0 and 50000");
        return ESP_FAIL;
    }
    if (!g_sensor_ok) {
        cJSON_Delete(json);
        httpd_resp_send_err(req, HTTPD_503_SERVICE_UNAVAILABLE, "Weight sensor is not ready");
        return ESP_FAIL;
    }
    if (g_dispensing) {
        cJSON_Delete(json);
        httpd_resp_send_err(req, HTTPD_409_CONFLICT, "Already dispensing");
        return ESP_FAIL;
    }
    g_target_g = (float)target->valuedouble;
    g_dispensing = true;
    g_dispense_start_ms = esp_timer_get_time() / 1000;
    cJSON_Delete(json);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, "{\"ok\":true}");
}

static esp_err_t stop_post(httpd_req_t *req)
{
    g_dispensing = false;
    servo_set_angle(SERVO_CLOSED_DEG);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, "{\"ok\":true,\"stopped\":true}");
}

static httpd_handle_t start_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 8;
    httpd_handle_t handle = NULL;
    if (httpd_start(&handle, &config) != ESP_OK) return NULL;

    const httpd_uri_t routes[] = {
        { .uri = "/", .method = HTTP_GET, .handler = root_get },
        { .uri = "/style.css", .method = HTTP_GET, .handler = css_get },
        { .uri = "/script.js", .method = HTTP_GET, .handler = js_get },
        { .uri = "/api/status", .method = HTTP_GET, .handler = status_get },
        { .uri = "/api/dispense", .method = HTTP_POST, .handler = dispense_post },
        { .uri = "/api/stop", .method = HTTP_POST, .handler = stop_post }
    };
    for (size_t i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i)
        httpd_register_uri_handler(handle, &routes[i]);
    return handle;
}

static void wifi_event_handler(void *arg, esp_event_base_t base,
                               int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "Wi-Fi disconnected; reconnecting");
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)data;
        ESP_LOGI(TAG, "Open dashboard at http://" IPSTR, IP2STR(&event->ip_info.ip));
        if (!server) server = start_webserver();
    }
}

static void wifi_init_sta(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));

    wifi_config_t wifi_config = { 0 };
    strlcpy((char *)wifi_config.sta.ssid, WIFI_SSID, sizeof(wifi_config.sta.ssid));
    strlcpy((char *)wifi_config.sta.password, WIFI_PASSWORD, sizeof(wifi_config.sta.password));
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

void app_main(void)
{
    esp_err_t nvs = nvs_flash_init();
    if (nvs == ESP_ERR_NVS_NO_FREE_PAGES || nvs == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs = nvs_flash_init();
    }
    ESP_ERROR_CHECK(nvs);

    ESP_ERROR_CHECK(hx711_init(HX711_DOUT_GPIO, HX711_SCK_GPIO));
    ESP_ERROR_CHECK(servo_init());
    servo_set_angle(SERVO_CLOSED_DEG);
    if (lcd_init() != ESP_OK) ESP_LOGW(TAG, "LCD init failed; check I2C wiring/address");

    ESP_LOGI(TAG, "Waiting for HX711 and capturing tare baseline...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    if (hx711_read_average(&g_tare_raw, 10) == ESP_OK) {
        g_sensor_ok = true;
        ESP_LOGI(TAG, "Tare baseline raw=%ld", (long)g_tare_raw);
    } else {
        ESP_LOGE(TAG, "HX711 not responding. Dispensing disabled.");
        g_sensor_ok = false;
    }

    wifi_init_sta();

    while (1) {
        int32_t raw;
        if (hx711_read_average(&raw, WEIGHT_AVERAGE_SAMPLES) == ESP_OK) {
            g_sensor_ok = true;
            g_weight_g = ((float)(raw - g_tare_raw)) / HX711_COUNTS_PER_GRAM;
            if (g_weight_g < 0 && g_weight_g > -5.0f) g_weight_g = 0;

            if (g_dispensing) {
                int64_t elapsed = (esp_timer_get_time() / 1000) - g_dispense_start_ms;
                if (g_weight_g >= g_target_g || elapsed > DISPENSE_TIMEOUT_MS) {
                    g_dispensing = false;
                    servo_set_angle(SERVO_CLOSED_DEG);
                    ESP_LOGI(TAG, "Dispense ended. measured=%.1f g target=%.1f g",
                             g_weight_g, g_target_g);
                } else {
                    servo_set_angle(SERVO_OPEN_DEG);
                }
            } else {
                servo_set_angle(SERVO_CLOSED_DEG);
            }

            char l1[17], l2[17];
            snprintf(l1, sizeof(l1), "Weight: %.1f g", g_weight_g);
            snprintf(l2, sizeof(l2), "%s", g_dispensing ? "Dispensing..." : "Ready");
            lcd_write_lines(l1, l2);
        } else {
            g_sensor_ok = false;
            g_dispensing = false;
            servo_set_angle(SERVO_CLOSED_DEG);
            lcd_write_lines("HX711 ERROR", "Check wiring");
            ESP_LOGE(TAG, "HX711 read timeout; gate closed");
        }
        vTaskDelay(pdMS_TO_TICKS(WEIGHT_SAMPLE_PERIOD_MS));
    }
}
