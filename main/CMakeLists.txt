idf_component_register(SRCS "main.cpp" "ScaleMQTT.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES hx711_sensor mqtt esp_wifi esp_event nvs_flash scale_service)