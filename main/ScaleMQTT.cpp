#include "ScaleMQTT.hpp"
#include "esp_log.h"
#include <cstring>
#include "driver/gpio.h"

static const char *TAG = "ScaleMQTT";
HX711Sensor* ScaleMQTT::m_sensor = nullptr;
esp_mqtt_client_handle_t ScaleMQTT::m_client = nullptr;

void ScaleMQTT::start(const char* brokerAddr) {
    m_sensor = new HX711Sensor(GPIO_NUM_4, GPIO_NUM_5); 
    m_sensor->init();

    esp_mqtt_client_config_t mqtt_cfg = {};
    mqtt_cfg.broker.address.uri = brokerAddr;
    
    m_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(m_client, MQTT_EVENT_DATA, mqtt_event_handler, nullptr);
    esp_mqtt_client_start(m_client);
    
}

void ScaleMQTT::mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    auto *event = (esp_mqtt_event_handle_t)event_data;
    
    if (event->event_id == MQTT_EVENT_DATA) {
        // כאן אנחנו מפענחים את הפקודה 0x57
        uint8_t cmdID = event->data[1]; // לפי הפרוטוקול בייט 1 הוא ה-Command ID
        
        if (cmdID == 0x57) { // Measure Weight
            float weight_f;
            if (m_sensor->getUnits(10, &weight_f) == ESP_OK) {
                int32_t weight_int = (int32_t)weight_f;
                sendResponse(event->data[0], 0, 0x57, 0x00, weight_int);
            }
        }
    }
}

void ScaleMQTT::sendResponse(uint8_t addr, uint8_t serial, uint8_t cmdID, uint8_t status, int32_t weight) {
    uint8_t payload[8];
    payload[0] = addr;      // Address
    payload[1] = cmdID;     // Command ID
    payload[2] = 0x02;      // Response Type (0x02 לפי הפרוטוקול)
    payload[3] = status;    // Status Code
    memcpy(&payload[4], &weight, 4); // 4 בייטים למשקל
    
    esp_mqtt_client_publish(m_client, ScaleConfig::MQTT::RES_TOPIC, (const char*)payload, 8, 1, 0);
}