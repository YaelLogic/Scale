#pragma once
#include <cstdint>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "mqtt_client.h"
#include "ScaleConfig.hpp"
#include "ScaleManager.hpp"
#include "protocol/ScaleProtocol.hpp"

class ScaleMQTT
{
public:
    // התחלת ה-MQTT ותזמון משימת ההאזנה
    static void start(const char *brokerAddr);

    // שליחת תשובה לפי הפרוטוקול (Address + Serial + CMD + Type + Status + ScaleId + Weight + Flags)
    static void sendResponse(uint8_t address, uint8_t serial, uint8_t cmdID, uint8_t status, uint8_t scaleId, int32_t weight, uint8_t flags = 0);
    static void scale_monitor_task(void *pvParameters);
    static void handleStartCommand(uint8_t address, uint8_t cmdID);

private:
    static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);
    static void sendScaleStatus(const ScaleUnit &scale);

    static ScaleManager *m_scaleManager;
    static esp_mqtt_client_handle_t m_client;
    static QueueHandle_t m_commandQueue;
    static bool m_started;
};