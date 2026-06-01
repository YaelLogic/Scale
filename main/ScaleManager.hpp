#pragma once

#include "ScaleHardwareConfig.hpp"
#include "ScaleUnit.hpp"
#include "esp_err.h"
#include <cstddef>
#include <cstdint>
#include <vector>

class ScaleManager
{
public:
    ScaleManager();

    esp_err_t init();
    ScaleUnit *getScale(uint8_t id);
    std::size_t getScaleCount() const;
    std::vector<ScaleUnit> &getScales();
    const std::vector<ScaleUnit> &getScales() const;

private:
    std::vector<ScaleUnit> m_scales;
};