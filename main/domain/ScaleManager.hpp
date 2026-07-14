#pragma once

#include "config/ScaleHardwareConfig.hpp"
#include "domain/ScaleUnit.hpp"
#include "protocol/ScaleProtocol.hpp"
#include "esp_err.h"
#include <cstddef>
#include <cstdint>
#include <vector>

class ScaleManager
{
public:
    ScaleManager();

    esp_err_t init();
    ExecutionStatusCode initializeAll();
    ExecutionStatusCode expectWeight(
        uint8_t scaleId,
        ExpectMode mode,
        uint16_t quantity,
        uint8_t commandSerial);
    ExecutionStatusCode cancelExpectation(uint8_t scaleId);
    ExecutionStatusCode tareScale(uint8_t scaleId);
    ExecutionStatusCode waitForNewBox(uint8_t scaleId);

    ScaleUnit *getScale(uint8_t id);
    std::size_t getScaleCount() const;
    std::vector<ScaleUnit> &getScales();
    const std::vector<ScaleUnit> &getScales() const;

private:
    std::vector<ScaleUnit> m_scales;
};