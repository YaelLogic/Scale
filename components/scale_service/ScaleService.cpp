#include "ScaleService.hpp"
#include <cmath>

ScaleService::ScaleService(
    gpio_num_t dout_pin,
    gpio_num_t sck_pin,
    float scaleFactor)
    : m_scaleFactor(scaleFactor),
      m_sensor(dout_pin, sck_pin),
      m_window{0},
      m_index(0),
      m_count(0),
      m_currentWeight(0),
      m_averageWeight(0),
      m_stable(false) {
}

esp_err_t ScaleService::init() {
    esp_err_t err = m_sensor.init();
    if (err != ESP_OK) {
        return err;
    }

    m_sensor.setScale(m_scaleFactor);
    return ESP_OK;
}

esp_err_t ScaleService::tare() {
    esp_err_t err = m_sensor.tare(30);

    if (err == ESP_OK) {
        resetStability();
    }

    return err;
}

esp_err_t ScaleService::update(uint8_t scaleId) {
    float weight = 0;

    esp_err_t err = m_sensor.getUnits(3, &weight, scaleId);
    if (err != ESP_OK) {
        return err;
    }

    if (weight > -EMPTY_THRESHOLD_GRAMS && weight < EMPTY_THRESHOLD_GRAMS) {
        weight = 0;
    }

    m_currentWeight = weight;

    m_window[m_index] = weight;
    m_index = (m_index + 1) % WINDOW_SIZE;

    if (m_count < WINDOW_SIZE) {
        m_count++;
    }

    m_averageWeight = calculateAverage();

    float minVal = calculateMin();
    float maxVal = calculateMax();

    m_stable = (m_count == WINDOW_SIZE) &&
               ((maxVal - minVal) <= STABLE_THRESHOLD_GRAMS);

    return ESP_OK;
}

float ScaleService::getWeight() const {
    return m_averageWeight;
}

bool ScaleService::isStable() const {
    return m_stable;
}

bool ScaleService::isEmpty() const {
    return std::fabs(m_averageWeight) <= EMPTY_THRESHOLD_GRAMS;
}

bool ScaleService::hasProduct() const {
    return !isEmpty();
}

float ScaleService::calculateAverage() const {
    if (m_count == 0) {
        return 0;
    }

    float sum = 0;

    for (int i = 0; i < m_count; i++) {
        sum += m_window[i];
    }

    return sum / m_count;
}

float ScaleService::calculateMin() const {
    if (m_count == 0) {
        return 0;
    }

    float minVal = m_window[0];

    for (int i = 1; i < m_count; i++) {
        if (m_window[i] < minVal) {
            minVal = m_window[i];
        }
    }

    return minVal;
}

float ScaleService::calculateMax() const {
    if (m_count == 0) {
        return 0;
    }

    float maxVal = m_window[0];

    for (int i = 1; i < m_count; i++) {
        if (m_window[i] > maxVal) {
            maxVal = m_window[i];
        }
    }

    return maxVal;
}

void ScaleService::resetStability() {
    m_index = 0;
    m_count = 0;
    m_currentWeight = 0;
    m_averageWeight = 0;
    m_stable = false;

    for (int i = 0; i < WINDOW_SIZE; i++) {
        m_window[i] = 0;
    }
}