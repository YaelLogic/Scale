#include "ScaleMQTT.hpp"
#include "esp_log.h"
#include <cstring>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "ScaleMQTT";
ScaleService *ScaleMQTT::m_scaleService = nullptr;
esp_mqtt_client_handle_t ScaleMQTT::m_client = nullptr;
bool ScaleMQTT::m_isTared = false;

void ScaleMQTT::start(const char *brokerAddr)
{

    m_scaleService = new ScaleService(GPIO_NUM_4, GPIO_NUM_5);

    ESP_ERROR_CHECK(m_scaleService->init());

    vTaskDelay(pdMS_TO_TICKS(10000));

    xTaskCreate(
        scale_monitor_task,
        "scale_monitor_task",
        4096,
        nullptr,
        5,
        nullptr);

    vTaskDelay(pdMS_TO_TICKS(10000));
    ESP_LOGI(TAG, "Scale ready. Send T command to tare.");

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
            m_isTared = true;
            sendResponse(address, 0, cmdID, 0x00, 0);
            return;
        }

        if (cmdID == 0x57)
        {
            ESP_LOGI(TAG, "Measure Weight command received");

            if (m_scaleService == nullptr)
            {
                if (!m_isTared)
                {
                    ESP_LOGW(TAG, "Scale was not tared yet");
                    sendResponse(address, 0, cmdID, 0x03, 0);
                    return;
                }
                ESP_LOGE(TAG, "Scale service is null");
                sendResponse(address, 0, cmdID, 0x03, 0);
                return;
            }

            ESP_LOGI(TAG, "Current weight=%.2f stable=%d empty=%d",
                     m_scaleService->getWeight(),
                     m_scaleService->isStable(),
                     m_scaleService->isEmpty());

            if (!m_scaleService->isStable())
            {
                ESP_LOGW(TAG, "Scale is not stable");
                sendResponse(address, 0, cmdID, 0x03, 0);
                return;
            }

            if (m_scaleService->isEmpty())
            {
                ESP_LOGW(TAG, "Scale is empty");
                sendResponse(address, 0, cmdID, 0x02, 0);
                return;
            }

            int32_t weight = (int32_t)m_scaleService->getWeight();

            ESP_LOGI(TAG, "Stable weight: %ld g", weight);

            sendResponse(address, 0, cmdID, 0x00, weight);
            return;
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

void ScaleMQTT::scale_monitor_task(void *pvParameters)
{
    while (true)
    {
        if (m_scaleService != nullptr)
        {
            esp_err_t err = m_scaleService->update();

            static uint32_t logCounter = 0;

            if (err == ESP_OK)
            {
                logCounter++;

                if (logCounter >= 4)
                {
                    logCounter = 0;

                    ESP_LOGI(TAG, "MONITOR weight=%.2f stable=%d empty=%d",
                             m_scaleService->getWeight(),
                             m_scaleService->isStable(),
                             m_scaleService->isEmpty());
                }
            }
            else
            {
                ESP_LOGW(TAG, "Scale monitor update failed");
            }
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}