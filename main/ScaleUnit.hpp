#pragma once

#include "driver/gpio.h"
#include "ScaleService.hpp"
#include "esp_err.h"
#include "protocol/ScaleProtocol.hpp"
#include <cstdint>

class ScaleUnit
{
public:
    ScaleUnit(uint8_t id, gpio_num_t doutPin, gpio_num_t sckPin, float scaleFactor, float reportDeltaGrams);
    esp_err_t init();
    esp_err_t update();
    esp_err_t tare();

    float getReportDeltaGrams() const;
    float getWeight() const;
    bool isStable() const;
    bool isEmpty() const;
    uint8_t getId() const;

    RunState getRunState() const;
    void setRunState(RunState runState);
    void startTareFlow();

    bool hasLastSentWeight() const;
    float getLastSentWeight() const;
    void setLastSentWeight(float weight);

    bool hasMovementDetected() const;
    void markMovementDetected();
    void clearMovementDetected();

private:
    uint8_t m_id;
    ScaleService m_scaleService;
    RunState m_runState;
    bool m_hasLastSentWeight;
    float m_lastSentWeight;
    bool m_movementDetected;
    float m_reportDeltaGrams;
};