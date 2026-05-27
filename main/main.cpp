#include "ScaleMQTT.hpp"
#include "ScaleConfig.hpp" 
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_wifi_default.h"
#include "esp_log.h"
#include <cstring>
#include "HX711Sensor.hpp"
#include "ScaleService.hpp"

static const char *TAG = "MAIN_SYSTEM";

static void wifi_event_handler(
    void* arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void* event_data
) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        ESP_LOGI(TAG, "WiFi started, connecting...");
        esp_wifi_connect();
    }

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "WiFi disconnected, reconnecting...");
        esp_wifi_connect();
    }

    if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ESP_LOGI(TAG, "WiFi connected, got IP");

        //ScaleMQTT::start(ScaleConfig::MQTT::BROKER_ADDRESS);
    }
}

void init_wifi() {
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        &wifi_event_handler,
        nullptr
    ));

    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &wifi_event_handler,
        nullptr
    ));

    wifi_config_t wifi_config = {};

    strncpy((char*)wifi_config.sta.ssid, ScaleConfig::WIFI::SSID, sizeof(wifi_config.sta.ssid));
    strncpy((char*)wifi_config.sta.password, ScaleConfig::WIFI::PASSWORD, sizeof(wifi_config.sta.password));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Connecting to WiFi: %s", ScaleConfig::WIFI::SSID);
}

// extern "C" void app_main(void) {
//     init_wifi(); 

//     while (true) {
//         vTaskDelay(pdMS_TO_TICKS(10000));
//     }
// }

// extern "C" void app_main(void) {

//     init_wifi();

//     HX711Sensor sensor(GPIO_NUM_4, GPIO_NUM_5);

//     ESP_ERROR_CHECK(sensor.init());

//     while (true) {

//         int32_t raw = 0;

//         if (sensor.readRaw(&raw) == ESP_OK) {
//             ESP_LOGI(TAG, "HX711 RAW: %ld", raw);
//         }
//         else {
//             ESP_LOGE(TAG, "Failed reading HX711");
//         }

//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }
// }
extern "C" void app_main(void) {

    init_wifi();

    HX711Sensor sensor(GPIO_NUM_4, GPIO_NUM_5);
    ESP_ERROR_CHECK(sensor.init());

    ESP_LOGI(TAG, "Wait 10 seconds for sensor warmup");
    vTaskDelay(pdMS_TO_TICKS(10000));

    ESP_LOGI(TAG, "Make sure scale is empty");
    vTaskDelay(pdMS_TO_TICKS(3000));

    ESP_LOGI(TAG, "Taring...");
    ESP_ERROR_CHECK(sensor.tare(30));

    sensor.setScale(206.2f);

    ESP_LOGI(TAG, "Tare done. Scale factor: 206.2");

    while (true) {

        int32_t raw = 0;
        float grams = 0;

        esp_err_t rawErr = sensor.readRaw(&raw);
        esp_err_t gramsErr = sensor.getUnits(5, &grams);

        if (rawErr == ESP_OK && gramsErr == ESP_OK) {

            if (grams > -5.0f && grams < 5.0f) {
                grams = 0.0f;
            }

            ESP_LOGI(TAG,
                     "RAW: %ld | Weight: %.2f g",
                     raw,
                     grams);
        }
        else {
            ESP_LOGE(TAG, "Scale read failed");
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}