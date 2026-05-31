#include "ScaleMQTT.hpp"
#include "esp_log.h"
#include <cstring>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "ScaleMQTT";
ScaleService *ScaleMQTT::m_scaleService = nullptr;
esp_mqtt_client_handle_t ScaleMQTT::m_client = nullptr;

void ScaleMQTT::start(const char *brokerAddr)
{

    m_scaleService = new ScaleService(GPIO_NUM_4, GPIO_NUM_5);

    ESP_ERROR_CHECK(m_scaleService->init());
    ESP_LOGI(TAG, "Taring scale...");

    ESP_ERROR_CHECK(m_scaleService->tare());
    ESP_LOGI(TAG, "Scale tare completed");

    esp_mqtt_client_config_t mqtt_cfg = {};
    mqtt_cfg.broker.address.uri = brokerAddr;

    m_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(m_client, MQTT_EVENT_ANY, mqtt_event_handler, nullptr);
    esp_mqtt_client_start(m_client);
}

void ScaleMQTT::mqtt_event_handler(
    void *handler_args,
    esp_event_base_t base,
    int32_t event_id,
    void *event_data)
{

    auto *event = (esp_mqtt_event_handle_t)event_data;

    if (event->event_id == MQTT_EVENT_CONNECTED)
    {
        ESP_LOGI(TAG, "MQTT connected");

        esp_mqtt_client_subscribe(
            event->client,
            ScaleConfig::MQTT::CMD_TOPIC,
            1);
    }

    if (event->event_id == MQTT_EVENT_DATA)
    {
        ESP_LOGI(TAG, "MQTT DATA RECEIVED");

        ESP_LOGI(TAG, "Topic: %.*s",
                 event->topic_len,
                 event->topic);

        ESP_LOGI(TAG, "Data len: %d",
                 event->data_len);

        if (event->data_len < 2)
        {
            ESP_LOGW(TAG, "Invalid command length");
            return;
        }

        const uint8_t *data = (const uint8_t *)event->data;

        uint8_t address = data[0];
        uint8_t cmdID = data[1];

        ESP_LOGI(TAG, "Address: 0x%02X", address);
        ESP_LOGI(TAG, "Command ID: 0x%02X", cmdID);

        if (cmdID == 0x54)
        {
            ESP_LOGI(TAG, "Tare Scale command received");

            esp_err_t err = m_scaleService->tare();

            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Tare failed");
                sendResponse(address, 0, cmdID, 0x03, 0);
                return;
            }

            ESP_LOGI(TAG, "Tare completed");
            sendResponse(address, 0, cmdID, 0x00, 0);
            return;
        }

        if (cmdID == 0x57)
        {
            ESP_LOGI(TAG, "Measure Weight command received");

            int32_t weight = 0;
            bool stable = false;

            for (int i = 0; i < 20; i++)
            {
                esp_err_t err = m_scaleService->update();

                ESP_LOGI(TAG, "weight=%ld stable=%d",
                         (int32_t)m_scaleService->getWeight(),
                         m_scaleService->isStable());
                         
                if (err != ESP_OK)
                {
                    ESP_LOGE(TAG, "Scale update failed");
                    sendResponse(address, 0, cmdID, 0x03, 0);
                    return;
                }

                if (m_scaleService->isStable())
                {
                    stable = true;
                    break;
                }

                vTaskDelay(pdMS_TO_TICKS(100));
            }

            if (!stable)
            {
                ESP_LOGW(TAG, "Scale stabilization timeout");
                sendResponse(address, 0, cmdID, 0x03, 0);
                return;
            }

            weight = (int32_t)m_scaleService->getWeight();

            ESP_LOGI(TAG, "Stable weight: %ld g", weight);

            sendResponse(address, 0, cmdID, 0x00, weight);
        }
    }
}

void ScaleMQTT::sendResponse(uint8_t addr, uint8_t serial, uint8_t cmdID, uint8_t status, int32_t weight)
{
    uint8_t payload[8];
    payload[0] = addr;               // Address
    payload[1] = cmdID;              // Command ID
    payload[2] = 0x02;               // Response Type (0x02 לפי הפרוטוקול)
    payload[3] = status;             // Status Code
    memcpy(&payload[4], &weight, 4); // 4 בייטים למשקל

    esp_mqtt_client_publish(m_client, ScaleConfig::MQTT::RES_TOPIC, (const char *)payload, 8, 1, 0);
}