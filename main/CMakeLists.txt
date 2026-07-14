idf_component_register(
    SRCS
        "app/main.cpp"
        "communication/ScaleMQTT.cpp"
        "domain/ScaleUnit.cpp"
        "domain/ScaleManager.cpp"
        "protocol/ScaleProtocolHandler.cpp"

    INCLUDE_DIRS
        "."
        "app"
        "config"
        "communication"
        "domain"
        "protocol"

    REQUIRES
        hx711_sensor
        mqtt
        esp_wifi
        esp_event
        esp_netif
        nvs_flash
        scale_service
)