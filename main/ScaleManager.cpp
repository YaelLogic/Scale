#include "ScaleManager.hpp"

ScaleManager::ScaleManager()
{
    m_scales.reserve(SCALE_COUNT);
    for (std::size_t index = 0; index < SCALE_COUNT; ++index)
    {
        const ScaleHardwareConfig &cfg = SCALE_HARDWARE_CONFIG[index];
        m_scales.emplace_back(cfg.id, cfg.doutPin, cfg.sckPin, cfg.scaleFactor, cfg.reportDeltaGrams);
    }
}

esp_err_t ScaleManager::init()
{
    for (ScaleUnit &scale : m_scales)
    {
        esp_err_t err = scale.init();
        if (err != ESP_OK)
        {
            return err;
        }
    }

    return ESP_OK;
}

ScaleUnit *ScaleManager::getScale(uint8_t id)
{
    for (ScaleUnit &scale : m_scales)
    {
        if (scale.getId() == id)
        {
            return &scale;
        }
    }

    return nullptr;
}

std::size_t ScaleManager::getScaleCount() const
{
    return m_scales.size();
}

std::vector<ScaleUnit> &ScaleManager::getScales()
{
    return m_scales;
}

const std::vector<ScaleUnit> &ScaleManager::getScales() const
{
    return m_scales;
}
