#include "HX711Sensor.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rom/ets_sys.h"
#include "esp_log.h"

HX711Sensor::HX711Sensor(gpio_num_t dout_pin, gpio_num_t sck_pin, uint8_t gain)
    : m_dout_pin(dout_pin), m_sck_pin(sck_pin), m_gain(gain), m_scale(1.0f), m_offset(0) {}

esp_err_t HX711Sensor::init() {
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << m_sck_pin);
    gpio_config(&io_conf);

    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << m_dout_pin);
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&io_conf);

    gpio_set_level(m_sck_pin, 0);
    return ESP_OK;
}

esp_err_t HX711Sensor::readRaw(int32_t *raw_value) {
    for (int i = 0; i < 100; i++) {
        if (gpio_get_level(m_dout_pin) == 0) break;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (gpio_get_level(m_dout_pin) == 1) return ESP_ERR_TIMEOUT;

    int32_t value = 0;
    for (int i = 0; i < 24; i++) {
        gpio_set_level(m_sck_pin, 1);
        ets_delay_us(1);
        value = (value << 1) | gpio_get_level(m_dout_pin);
        gpio_set_level(m_sck_pin, 0);
        ets_delay_us(1);
    }

    for (int i = 0; i < (int)m_gain; i++) {
        gpio_set_level(m_sck_pin, 1);
        ets_delay_us(1);
        gpio_set_level(m_sck_pin, 0);
        ets_delay_us(1);
    }

    if (value & 0x800000) value |= 0xFF000000;
    *raw_value = value;
    return ESP_OK;
}

esp_err_t HX711Sensor::tare(size_t times) {
    int64_t sum = 0;
    int32_t raw = 0;
    for (size_t i = 0; i < times; i++) {
        if (readRaw(&raw) != ESP_OK) return ESP_FAIL;
        sum += raw;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    m_offset = sum / times;
    return ESP_OK;
}

void HX711Sensor::setScale(float scale) {
    m_scale = scale;
}

esp_err_t HX711Sensor::getUnits(size_t times, float *weight, uint8_t scaleId) {
    int64_t sum = 0;
    int32_t raw = 0;
    for (size_t i = 0; i < times; i++) {
        if (readRaw(&raw) != ESP_OK) return ESP_FAIL;
        //ESP_LOGI("RAW_DEBUG", "Scale %d RAW: %ld", scaleId, raw);
        sum += raw;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    int32_t avg = sum / times;
    *weight = (float)(avg - m_offset) / m_scale;
    return ESP_OK;
}