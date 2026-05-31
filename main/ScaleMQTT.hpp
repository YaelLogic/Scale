#pragma once
#include "mqtt_client.h"
#include "ScaleConfig.hpp"
#include "ScaleService.hpp"

class ScaleMQTT {
public:
    // התחלת ה-MQTT ותזמון משימת ההאזנה
    static void start(const char* brokerAddr);
    
    // שליחת תשובה לפי הפרוטוקול (Address + Serial + CMD + Type + Status + Weight)
    static void sendResponse(uint8_t address, uint8_t serial, uint8_t cmdID, uint8_t status, int32_t weight);
    static void scale_monitor_task(void *pvParameters);

private:
    static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);
    static ScaleService* m_scaleService;
    static esp_mqtt_client_handle_t m_client;
    static bool m_isTared;
};