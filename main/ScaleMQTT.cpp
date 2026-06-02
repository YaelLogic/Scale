#include "ScaleMQTT.hpp"
#include "ScaleConfig.hpp"
#include "esp_log.h"
#include "mqtt_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <cstring>
#include <cmath>
#include <cstdio>

static constexpr const char *TAG = "ScaleMQTT";
static ScaleManager s_scaleManager;

ScaleManager *ScaleMQTT::m_scaleManager = &s_scaleManager;
esp_mqtt_client_handle_t ScaleMQTT::m_client = nullptr;
QueueHandle_t ScaleMQTT::m_commandQueue = nullptr;
bool ScaleMQTT::m_started = false;

void ScaleMQTT::start(const char *brokerAddr)
{
    if (m_client != nullptr)
    {
        ESP_LOGW(TAG, "MQTT already started");
        return;
    }

    esp_err_t err = m_scaleManager->init();
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize ScaleManager: %s", esp_err_to_name(err));
        return;
    }

    esp_mqtt_client_config_t mqtt_cfg = {};
    mqtt_cfg.broker.address.uri = brokerAddr;

    m_client = esp_mqtt_client_init(&mqtt_cfg);
    if (m_client == nullptr)
    {
        ESP_LOGE(TAG, "Failed to create MQTT client");
        return;
    }

    m_commandQueue = xQueueCreate(4, sizeof(uint8_t));
    if (m_commandQueue == nullptr)
    {
        ESP_LOGE(TAG, "Failed to create MQTT command queue");
        return;
    }

    esp_mqtt_client_register_event(m_client, MQTT_EVENT_ANY, mqtt_event_handler, nullptr);
    esp_mqtt_client_start(m_client);
}

void ScaleMQTT::mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = static_cast<esp_mqtt_event_handle_t>(event_data);
    if (event == nullptr)
    {
        return;
    }

    switch (event_id)
    {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT connected");
        esp_mqtt_client_subscribe(m_client, ScaleConfig::MQTT::CMD_TOPIC, 0);
        ESP_LOGI(TAG, "Subscribed to CMD topic: %s", ScaleConfig::MQTT::CMD_TOPIC);

        if (!m_started)
        {
            xTaskCreate(scale_monitor_task, "scale_monitor_task", 4096, nullptr, 5, nullptr);
            m_started = true;
        }
        break;

    case MQTT_EVENT_DATA:
        if (event->topic_len == std::strlen(ScaleConfig::MQTT::CMD_TOPIC) &&
            std::memcmp(event->topic, ScaleConfig::MQTT::CMD_TOPIC, event->topic_len) == 0 &&
            event->data_len > 0)
        {
            uint8_t command = static_cast<uint8_t>(event->data[0]);

            ESP_LOGI(TAG, "MQTT command received: 0x%02X", command);

            if (command == static_cast<uint8_t>(CommandID::Start))
            {
                ESP_LOGI(TAG, "START command accepted and queued");
                if (m_commandQueue != nullptr)
                {
                    BaseType_t result = xQueueSend(m_commandQueue, &command, 0);
                    if (result != pdTRUE)
                    {
                        ESP_LOGW(TAG, "MQTT command queue full");
                    }
                }
            }
        }
        break;

    default:
        break;
    }
}

void ScaleMQTT::handleStartCommand(uint8_t address, uint8_t cmdID)
{
    for (ScaleUnit &scale : m_scaleManager->getScales())
    {
        scale.startTareFlow();
        ESP_LOGI(TAG, "Scale %u start tare flow", scale.getId());
        sendScaleStatus(scale);
    }
}

void ScaleMQTT::scale_monitor_task(void *pvParameters)
{
    (void)pvParameters;

    while (true)
    {
        if (m_commandQueue != nullptr)
        {
            uint8_t queuedCommand = 0;
            while (xQueueReceive(m_commandQueue, &queuedCommand, 0) == pdTRUE)
            {
                handleStartCommand(0, queuedCommand);
            }
        }

        if (m_scaleManager == nullptr)
        {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        for (ScaleUnit &scale : m_scaleManager->getScales())
        {
            if (scale.getRunState() == RunState::WAITING_FOR_STABLE_TARE)
            {
                esp_err_t err = scale.update();
                if (err != ESP_OK)
                {
                    continue;
                }

                if (scale.isStable())
                {
                    ESP_LOGI(
                        TAG,
                        "Scale %u stable before tare, weight=%.2f",
                        scale.getId(),
                        scale.getWeight());

                    esp_err_t tareErr = scale.tare();
                    if (tareErr == ESP_OK)
                    {
                        ESP_LOGI(TAG, "Scale %u tare done", scale.getId());

                        scale.setRunState(RunState::MONITORING);

                        scale.setLastSentWeight(0.0f);
                        scale.clearMovementDetected();

                        ESP_LOGI(TAG, "Scale %u entered MONITORING", scale.getId());

                        sendScaleStatus(scale);
                    }
                    else
                    {
                        ESP_LOGE(TAG, "Scale %u tare failed: %s", scale.getId(), esp_err_to_name(tareErr));
                    }
                }
                continue;
            }

            if (scale.getRunState() != RunState::MONITORING)
            {
                continue;
            }

            esp_err_t err = scale.update();
            if (err != ESP_OK)
            {
                continue;
            }

            if (!scale.isStable())
            {
                scale.markMovementDetected();

                ESP_LOGI(
                    TAG,
                    "Scale %u movement detected, waiting for stability, weight=%.2f",
                    scale.getId(),
                    scale.getWeight());
                continue;
            }

            float weight = scale.getWeight();
            float lastReported = scale.hasLastSentWeight() ? scale.getLastSentWeight() : 0.0f;
            float delta = std::fabs(weight - lastReported);

            if (scale.hasMovementDetected() && delta >= scale.getReportDeltaGrams())
            {
                ESP_LOGI(
                    TAG,
                    "Scale %u reportable weight change: current=%.2f lastReported=%.2f delta=%.2f threshold=%.2f",
                    scale.getId(),
                    weight,
                    lastReported,
                    delta,
                    scale.getReportDeltaGrams());

                scale.setLastSentWeight(weight);
                scale.clearMovementDetected();

                sendResponse(
                    0,
                    0,
                    static_cast<uint8_t>(CommandID::Start),
                    static_cast<uint8_t>(StatusCode::OK),
                    scale.getId(),
                    static_cast<int32_t>(std::round(weight)),
                    0);

                sendScaleStatus(scale);
                ESP_LOGI(TAG, "Scale %u RES and STT published", scale.getId());
            }
            else if (scale.hasMovementDetected())
            {
                ESP_LOGI(
                    TAG,
                    "Scale %u stable after movement but delta too small: current=%.2f lastReported=%.2f delta=%.2f",
                    scale.getId(),
                    weight,
                    lastReported,
                    delta);

                scale.clearMovementDetected();
            }
        }

        vTaskDelay(pdMS_TO_TICKS(80));
    }
}

void ScaleMQTT::sendResponse(uint8_t address, uint8_t serial, uint8_t cmdID, uint8_t status, uint8_t scaleId, int32_t weight, uint8_t flags)
{
    uint8_t payload[11];
    payload[0] = address;
    payload[1] = serial;
    payload[2] = cmdID;
    payload[3] = static_cast<uint8_t>(ResponseType::DataResponse);
    payload[4] = status;
    payload[5] = scaleId;
    payload[6] = flags;
    payload[7] = static_cast<uint8_t>((weight >> 24) & 0xFF);
    payload[8] = static_cast<uint8_t>((weight >> 16) & 0xFF);
    payload[9] = static_cast<uint8_t>((weight >> 8) & 0xFF);
    payload[10] = static_cast<uint8_t>(weight & 0xFF);

    esp_mqtt_client_publish(m_client, ScaleConfig::MQTT::RES_TOPIC, reinterpret_cast<const char *>(payload), sizeof(payload), 1, 0);
}

void ScaleMQTT::sendScaleStatus(const ScaleUnit &scale)
{
    char buffer[128];
    int length = std::snprintf(
        buffer,
        sizeof(buffer),
        "{\"scaleId\":%u,\"runState\":%u,\"stable\":%u,\"weight\":%.2f}",
        scale.getId(),
        static_cast<uint8_t>(scale.getRunState()),
        scale.isStable() ? 1u : 0u,
        scale.getWeight());

    if (length > 0)
    {
        esp_mqtt_client_publish(m_client, ScaleConfig::MQTT::STT_TOPIC, buffer, static_cast<int32_t>(length), 1, 0);
    }
}
