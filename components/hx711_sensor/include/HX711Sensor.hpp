#pragma once
#include "driver/gpio.h"
#include "esp_err.h"

class HX711Sensor {
public:
    HX711Sensor(gpio_num_t dout_pin, gpio_num_t sck_pin, uint8_t gain = 1);
    ~HX711Sensor() = default;

    esp_err_t init();
    esp_err_t readRaw(int32_t *raw_value);
    esp_err_t tare(size_t times = 10);
    void setScale(float scale);
    esp_err_t getUnits(size_t times, float *weight, uint8_t scaleId = 0);

private:
    gpio_num_t m_dout_pin;
    gpio_num_t m_sck_pin;
    uint8_t m_gain;
    float m_scale;
    int32_t m_offset;
};