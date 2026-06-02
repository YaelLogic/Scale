#pragma once

#include "driver/gpio.h"
#include "HX711Sensor.hpp"
#include "esp_err.h"

class ScaleService {
public:
    ScaleService(gpio_num_t dout_pin, gpio_num_t sck_pin, float scaleFactor);

    esp_err_t init();
    esp_err_t tare();
    void resetStability();
    esp_err_t update(uint8_t scaleId = 0);

    float getWeight() const;
    bool isStable() const;
    bool isEmpty() const;
    bool hasProduct() const;

private:
    static constexpr float EMPTY_THRESHOLD_GRAMS = 5.0f;
    static constexpr float STABLE_THRESHOLD_GRAMS = 4.0f;
    static constexpr int WINDOW_SIZE = 5;
    
    float m_scaleFactor;
    HX711Sensor m_sensor;

    float m_window[WINDOW_SIZE];
    int m_index;
    int m_count;

    float m_currentWeight;
    float m_averageWeight;
    bool m_stable;

    float calculateAverage() const;
    float calculateMin() const;
    float calculateMax() const;
};