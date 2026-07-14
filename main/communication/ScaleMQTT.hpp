#pragma once

#include "mqtt_client.h"
#include "domain/ScaleManager.hpp"
#include "protocol/ScaleProtocol.hpp"
#include "protocol/ScaleProtocolHandler.hpp"
#include <cstdint>

class ScaleMQTT
{
public:
    static void start(const char *brokerAddr);

private:
    static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);
    static void scale_monitor_task(void *pvParameters);

    static bool parseCommand(const char *data, int dataLen, ScaleCommand &command);

    static void publishParserResponse(const ScaleCommand &command, ParserStatusCode status);
    static void publishExecutionResponse(const ScaleCommand &command, ExecutionStatusCode status);
    static void publishEvent(uint8_t scaleId, EventType eventType, int32_t weight);
    static void publishStatus(const ScaleUnit &scale);

    static const char *stateToString(ScaleState state);

    static ScaleManager *m_scaleManager;
    static ScaleProtocolHandler *m_protocolHandler;
    static esp_mqtt_client_handle_t m_client;
    static bool m_started;
};