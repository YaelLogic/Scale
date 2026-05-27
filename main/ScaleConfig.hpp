#pragma once

#define SCALE_NAME "weight-2"

namespace ScaleConfig {
    namespace WIFI {
        inline constexpr const char* SSID = "ROBOT";
        inline constexpr const char* PASSWORD = "0504141078";
    }

    namespace MQTT {
        inline constexpr const char* BROKER_ADDRESS = "mqtt://192.168.68.51:1883";

        inline constexpr const char* LOG_TOPIC = SCALE_NAME "/log";
        inline constexpr const char* RES_TOPIC = SCALE_NAME "/res";
        inline constexpr const char* CMD_TOPIC = SCALE_NAME "/cmd";
        inline constexpr const char* STT_TOPIC = SCALE_NAME "/stt";
    }
}