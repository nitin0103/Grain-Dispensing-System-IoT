idf_component_register(
    SRCS "app_main.c" "hx711.c" "servo.c" "lcd_i2c.c"
    INCLUDE_DIRS "."
    EMBED_TXTFILES "www/index.html" "www/style.css" "www/script.js"
    REQUIRES esp_wifi esp_event nvs_flash esp_netif esp_http_server driver json
)
