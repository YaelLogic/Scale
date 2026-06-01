idf_component_register(
    SRCS
        "main.cpp"
        "ScaleMQTT.cpp"
        "ScaleUnit.cpp"
        "ScaleManager.cpp"
    INCLUDE_DIRS "."
    REQUIRES
        hx711_sensor
        mqtt
        esp_wifi
        esp_event
        esp_netif
        nvs_flash
        scale_service
)