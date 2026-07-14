#include "communication/ScaleMQTT.hpp"
#include "config/ScaleConfig.hpp"

#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_timer.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static constexpr const char *TAG = "ScaleMQTT";

static ScaleManager s_scaleManager;
static ScaleProtocolHandler s_protocolHandler(s_scaleManager);

ScaleManager *ScaleMQTT::m_scaleManager = &s_scaleManager;
ScaleProtocolHandler *ScaleMQTT::m_protocolHandler = &s_protocolHandler;
esp_mqtt_client_handle_t ScaleMQTT::m_client = nullptr;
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

    esp_mqtt_client_register_event(m_client, MQTT_EVENT_ANY, mqtt_event_handler, nullptr);
    esp_mqtt_client_start(m_client);
}

void ScaleMQTT::mqtt_event_handler(
    void *handler_args,
    esp_event_base_t base,
    int32_t event_id,
    void *event_data)
{
    (void)handler_args;
    (void)base;

    esp_mqtt_event_handle_t event = static_cast<esp_mqtt_event_handle_t>(event_data);
    if (event == nullptr)
    {
        return;
    }

    switch (event_id)
    {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT connected");

        esp_mqtt_client_subscribe(m_client, ScaleConfig::MQTT::CMD_TOPIC, 1);
        ESP_LOGI(TAG, "Subscribed to CMD topic: %s", ScaleConfig::MQTT::CMD_TOPIC);

        if (!m_started)
        {
            xTaskCreate(scale_monitor_task, "scale_monitor_task", 4096, nullptr, 5, nullptr);
            m_started = true;
        }
        break;

    case MQTT_EVENT_DATA:
    {
        bool topicMatches =
            event->topic_len == static_cast<int>(std::strlen(ScaleConfig::MQTT::CMD_TOPIC)) &&
            std::memcmp(event->topic, ScaleConfig::MQTT::CMD_TOPIC, event->topic_len) == 0;

        if (!topicMatches)
        {
            return;
        }

        ScaleCommand command = {};
        bool parsed = parseCommand(event->data, event->data_len, command);

        if (!parsed)
        {
            ESP_LOGW(TAG, "Invalid command length. data_len=%d", event->data_len);
            return;
        }

        ESP_LOGI(
            TAG,
            "CMD received: address=%u serial=%u opcode=0x%02X payloadLen=%u",
            command.address,
            command.serial,
            static_cast<uint8_t>(command.commandId),
            command.payloadLength);

        ProtocolResult result = m_protocolHandler->handleCommand(command);

        publishParserResponse(command, result.parserStatus);

        if (result.shouldSendExecutionResponse)
        {
            publishExecutionResponse(command, result.executionStatus);
        }

        if (command.commandId == CommandID::INITIALIZE &&
            result.parserStatus == ParserStatusCode::OK &&
            result.executionStatus == ExecutionStatusCode::OK)
        {
            for (const ScaleUnit &scale : m_scaleManager->getScales())
            {
                publishEvent(
                    scale.getId(),
                    EventType::SCALE_READY,
                    0);
            }
        }

        for (const ScaleUnit &scale : m_scaleManager->getScales())
        {
            publishStatus(scale);
        }

        break;
    }

    default:
        break;
    }
}

bool ScaleMQTT::parseCommand(const char *data, int dataLen, ScaleCommand &command)
{
    if (data == nullptr || dataLen < 3)
    {
        return false;
    }

    command.address = static_cast<uint8_t>(data[0]);
    command.serial = static_cast<uint8_t>(data[1]);
    command.commandId = static_cast<CommandID>(static_cast<uint8_t>(data[2]));

    int payloadLen = dataLen - 3;
    if (payloadLen > static_cast<int>(sizeof(command.payload)))
    {
        return false;
    }

    command.payloadLength = static_cast<uint8_t>(payloadLen);

    for (int i = 0; i < payloadLen; ++i)
    {
        command.payload[i] = static_cast<uint8_t>(data[3 + i]);
    }

    return true;
}

void ScaleMQTT::scale_monitor_task(void *pvParameters)
{
    (void)pvParameters;

    while (true)
    {
        if (m_scaleManager == nullptr)
        {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        for (ScaleUnit &scale : m_scaleManager->getScales())
        {
            esp_err_t err = scale.update();
            if (err != ESP_OK)
            {
                publishEvent(scale.getId(), EventType::SCALE_ERROR, 0);
                publishStatus(scale);
                continue;
            }

            ScaleState state = scale.getState();

            if (state == ScaleState::WAITING_FOR_WEIGHT && scale.hasActiveExpectation())
            {
                int64_t nowUs = esp_timer_get_time();
                int64_t elapsedUs = nowUs - scale.getExpectationStartTimeUs();

                if (elapsedUs >= ScaleConfig::EXPECTATION_TIMEOUT_US)
                {
                    ScaleCommand timeoutCommand = {};
                    timeoutCommand.address = scale.getId();
                    timeoutCommand.serial = scale.getExpectationSerial();
                    timeoutCommand.commandId = CommandID::EXPECT_WEIGHT;

                    publishExecutionResponse(timeoutCommand, ExecutionStatusCode::EXPECTATION_TIMEOUT);

                    scale.cancelExpectation();
                    publishStatus(scale);

                    continue;
                }
            }

            if (state == ScaleState::WAITING_FOR_WEIGHT || state == ScaleState::READY)
            {
                if (!scale.isStable())
                {
                    scale.markMovementDetected();
                    continue;
                }

                const float currentWeight = scale.getWeight();

                // בפעם הראשונה שבה המשקל יציב, שומרים אותו כנקודת בסיס.
                if (!scale.hasLastSentWeight())
                {
                    scale.setLastSentWeight(currentWeight);
                    scale.clearMovementDetected();
                    continue;
                }

                const float previousWeight = scale.getLastSentWeight();
                const float weightDelta = currentWeight - previousWeight;
                const float absoluteDelta = std::fabs(weightDelta);

                if (!scale.hasMovementDetected() ||
                    absoluteDelta < scale.getReportDeltaGrams())
                {
                    continue;
                }

                EventType eventType = EventType::UNEXPECTED_WEIGHT_CHANGE;

                if (scale.hasActiveExpectation())
                {
                    const ExpectMode mode = scale.getExpectMode();
                    bool expectationCompleted = false;

                    if (mode == ExpectMode::ADD && weightDelta > 0.0f)
                    {
                        eventType = EventType::WEIGHT_ADDED;
                        expectationCompleted = true;
                    }
                    else if (mode == ExpectMode::REMOVE && weightDelta < 0.0f)
                    {
                        eventType = EventType::WEIGHT_REMOVED;
                        expectationCompleted = true;
                    }

                    if (expectationCompleted)
                    {
                        scale.cancelExpectation();
                    }
                }

                const int32_t roundedDelta =
                    static_cast<int32_t>(std::round(weightDelta));

                scale.setLastSentWeight(currentWeight);
                scale.clearMovementDetected();

                publishEvent(
                    scale.getId(),
                    eventType,
                    roundedDelta);

                publishStatus(scale);
            }
            if (state == ScaleState::WAITING_FOR_NEW_BOX)
            {
                /*
                 * בזמן תנועה המשקל אינו יציב.
                 * שומרים שהיה שינוי פיזי וממתינים לחזרה ליציבות.
                 */
                if (!scale.isStable())
                {
                    scale.markMovementDetected();
                    continue;
                }

                /*
                 * חייבת להיות נקודת בסיס כדי לחשב את שינוי המשקל.
                 */
                if (!scale.hasLastSentWeight())
                {
                    scale.setLastSentWeight(scale.getWeight());
                    scale.clearMovementDetected();
                    continue;
                }

                const NewBoxStage newBoxStage = scale.getNewBoxStage();
                const float currentWeight = scale.getWeight();
                const float baselineWeight = scale.getLastSentWeight();
                const float weightDelta = currentWeight - baselineWeight;

                /*
                 * שלב ראשון:
                 * ממתינים להסרת הארגז הישן.
                 *
                 * ארגז שעבר TARE אינו בהכרח מחזיר את המשקל ל-0
                 * לאחר הסרתו. לכן בודקים ירידה יציבה ומשמעותית.
                 */
                if (newBoxStage == NewBoxStage::WAITING_FOR_REMOVAL)
                {
                    if (!scale.hasMovementDetected())
                    {
                        continue;
                    }

                    if (weightDelta <= -ScaleConfig::BOX_CHANGE_THRESHOLD_GRAMS)
                    {
                        const int32_t removedWeight =
                            static_cast<int32_t>(std::round(weightDelta));

                        /*
                         * markOldBoxRemoved מעבירה לשלב ההנחה
                         * ושומרת את המשקל הנוכחי כנקודת בסיס חדשה.
                         */
                        scale.markOldBoxRemoved();

                        publishEvent(
                            scale.getId(),
                            EventType::BOX_REMOVED,
                            removedWeight);

                        publishStatus(scale);
                    }
                    else
                    {
                        /*
                         * הייתה תנועה, אך לא ירידה מספקת
                         * כדי לקבוע שהארגז הוסר.
                         */
                        scale.clearMovementDetected();
                    }

                    continue;
                }

                /*
                 * שלב שני:
                 * ממתינים להנחת ארגז חדש.
                 *
                 * נקודת הבסיס היא הקריאה שנשמרה ללא ארגז.
                 * הנחת ארגז חדש צריכה ליצור עלייה יציבה.
                 */
                if (newBoxStage == NewBoxStage::WAITING_FOR_PLACEMENT)
                {
                    if (!scale.hasMovementDetected())
                    {
                        continue;
                    }

                    if (weightDelta < ScaleConfig::BOX_CHANGE_THRESHOLD_GRAMS)
                    {
                        /*
                         * העלייה קטנה מדי ולכן עדיין לא זוהה ארגז חדש.
                         */
                        scale.clearMovementDetected();
                        continue;
                    }

                    const int32_t newBoxWeight =
                        static_cast<int32_t>(std::round(weightDelta));

                    esp_err_t tareErr = scale.tare();

                    if (tareErr != ESP_OK)
                    {
                        scale.setState(ScaleState::ERROR);

                        publishEvent(
                            scale.getId(),
                            EventType::SCALE_ERROR,
                            0);

                        publishStatus(scale);
                        continue;
                    }

                    publishEvent(
                        scale.getId(),
                        EventType::TARE_COMPLETED,
                        newBoxWeight);

                    scale.completeNewBoxFlow();

                    publishEvent(
                        scale.getId(),
                        EventType::NEW_BOX_READY,
                        0);

                    publishStatus(scale);

                    continue;
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(80));
    }
}

void ScaleMQTT::publishParserResponse(const ScaleCommand &command, ParserStatusCode status)
{
    uint8_t payload[5];

    payload[0] = command.address;
    payload[1] = command.serial;
    payload[2] = static_cast<uint8_t>(command.commandId);
    payload[3] = static_cast<uint8_t>(ResponseType::ParserResponse);
    payload[4] = static_cast<uint8_t>(status);

    esp_mqtt_client_publish(
        m_client,
        ScaleConfig::MQTT::RES_TOPIC,
        reinterpret_cast<const char *>(payload),
        sizeof(payload),
        1,
        0);
}

void ScaleMQTT::publishExecutionResponse(const ScaleCommand &command, ExecutionStatusCode status)
{
    uint8_t payload[5];

    payload[0] = command.address;
    payload[1] = command.serial;
    payload[2] = static_cast<uint8_t>(command.commandId);
    payload[3] = static_cast<uint8_t>(ResponseType::ExecutionResponse);
    payload[4] = static_cast<uint8_t>(status);

    esp_mqtt_client_publish(
        m_client,
        ScaleConfig::MQTT::RES_TOPIC,
        reinterpret_cast<const char *>(payload),
        sizeof(payload),
        1,
        0);
}

void ScaleMQTT::publishEvent(uint8_t scaleId, EventType eventType, int32_t weight)
{
    uint8_t payload[10];

    payload[0] = scaleId;
    payload[1] = 0;
    payload[2] = 0;
    payload[3] = static_cast<uint8_t>(ResponseType::EventResponse);
    payload[4] = static_cast<uint8_t>(eventType);
    payload[5] = static_cast<uint8_t>((weight >> 24) & 0xFF);
    payload[6] = static_cast<uint8_t>((weight >> 16) & 0xFF);
    payload[7] = static_cast<uint8_t>((weight >> 8) & 0xFF);
    payload[8] = static_cast<uint8_t>(weight & 0xFF);
    payload[9] = 0;

    esp_mqtt_client_publish(
        m_client,
        ScaleConfig::MQTT::RES_TOPIC,
        reinterpret_cast<const char *>(payload),
        sizeof(payload),
        1,
        0);
}

void ScaleMQTT::publishStatus(const ScaleUnit &scale)
{
    char buffer[192];

    int length = std::snprintf(
        buffer,
        sizeof(buffer),
        "{\"scaleId\":%u,\"state\":\"%s\",\"grossWeight\":%.2f,\"stable\":%s,\"expectation\":%s,\"boxPresent\":%s}",
        scale.getId(),
        stateToString(scale.getState()),
        scale.getWeight(),
        scale.isStable() ? "true" : "false",
        scale.hasActiveExpectation() ? "true" : "false",
        scale.isBoxPresent() ? "true" : "false");

    if (length > 0)
    {
        esp_mqtt_client_publish(
            m_client,
            ScaleConfig::MQTT::STT_TOPIC,
            buffer,
            length,
            0,
            0);
    }
}

const char *ScaleMQTT::stateToString(ScaleState state)
{
    switch (state)
    {
    case ScaleState::OFFLINE:
        return "OFFLINE";
    case ScaleState::INITIALIZING:
        return "INITIALIZING";
    case ScaleState::IDLE:
        return "IDLE";
    case ScaleState::READY:
        return "READY";
    case ScaleState::WAITING_FOR_WEIGHT:
        return "WAITING_FOR_WEIGHT";
    case ScaleState::MONITORING:
        return "MONITORING";
    case ScaleState::WAITING_FOR_NEW_BOX:
        return "WAITING_FOR_NEW_BOX";
    case ScaleState::ERROR:
        return "ERROR";
    default:
        return "UNKNOWN";
    }
}