#pragma once

#include "driver/gpio.h"
#include "ScaleService.hpp"
#include "esp_err.h"
#include "protocol/ScaleProtocol.hpp"
#include <cstdint>
#include "esp_timer.h"

class ScaleUnit
{
public:
    ScaleUnit(uint8_t id, gpio_num_t doutPin, gpio_num_t sckPin, float scaleFactor, float reportDeltaGrams);

    esp_err_t init();
    esp_err_t update();
    esp_err_t tare();
    esp_err_t initializeWithBox();

    float getReportDeltaGrams() const;
    float getWeight() const;
    bool isStable() const;
    bool isEmpty() const;
    bool isBoxPresent() const;
    void setBoxPresent(bool present);
    uint8_t getId() const;
    int64_t getExpectationStartTimeUs() const;

    uint8_t getExpectationSerial() const;

    ScaleState getState() const;
    void setState(ScaleState state);

    void startExpectation(
        ExpectMode mode,
        uint16_t quantity,
        uint8_t commandSerial);
    ExpectMode getExpectMode() const;
    uint16_t getExpectedQuantity() const;
    void cancelExpectation();
    bool hasActiveExpectation() const;

    void startNewBoxFlow();

    NewBoxStage getNewBoxStage() const;
    void markOldBoxRemoved();
    void completeNewBoxFlow();

    bool hasLastSentWeight() const;
    float getLastSentWeight() const;
    void setLastSentWeight(float weight);
    void clearLastSentWeight();

    bool hasMovementDetected() const;
    void markMovementDetected();
    void clearMovementDetected();

private:
    uint8_t m_id;
    ScaleService m_scaleService;

    ScaleState m_state;

    bool m_expectationActive;
    ExpectMode m_expectMode;
    uint16_t m_expectedQuantity;
    int64_t m_expectationStartTimeUs;
    uint8_t m_expectationSerial;
    bool m_hasLastSentWeight;
    float m_lastSentWeight;
    bool m_movementDetected;

    NewBoxStage m_newBoxStage;
    bool m_boxPresent;

    float m_reportDeltaGrams;
};