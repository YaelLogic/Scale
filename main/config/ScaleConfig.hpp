#pragma once

#include <cstdint>

#define SCALE_NAME "weight-2"

namespace ScaleConfig
{

    inline constexpr int64_t EXPECTATION_TIMEOUT_US = 30000000;
    inline constexpr float BOX_CHANGE_THRESHOLD_GRAMS = 15.0f;
    
    namespace WIFI
    {
        inline constexpr const char *SSID = "Hamazon";
        inline constexpr const char *PASSWORD = "0504141078";
    }

    namespace MQTT
    {
        inline constexpr const char *BROKER_ADDRESS = "mqtt://192.168.1.3:1883";

        inline constexpr const char *LOG_TOPIC = SCALE_NAME "/log";
        inline constexpr const char *RES_TOPIC = SCALE_NAME "/res";
        inline constexpr const char *CMD_TOPIC = SCALE_NAME "/cmd";
        inline constexpr const char *STT_TOPIC = SCALE_NAME "/stt";
    }
}