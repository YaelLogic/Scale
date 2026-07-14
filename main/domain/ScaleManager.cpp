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

ExecutionStatusCode ScaleManager::initializeAll()
{
    for (ScaleUnit &scale : m_scales)
    {
        if (!scale.isStable())
        {
            return ExecutionStatusCode::NOT_STABLE;
        }

        esp_err_t err = scale.initializeWithBox();
        if (err != ESP_OK)
        {
            return ExecutionStatusCode::TARE_TIMEOUT;
        }
    }

    return ExecutionStatusCode::OK;
}

ExecutionStatusCode ScaleManager::expectWeight(
    uint8_t scaleId,
    ExpectMode mode,
    uint16_t quantity,
    uint8_t commandSerial)
{
    ScaleUnit *scale = getScale(scaleId);
    if (scale == nullptr)
    {
        return ExecutionStatusCode::INVALID_STATE;
    }

    if (scale->getState() != ScaleState::READY)
    {
        return ExecutionStatusCode::SCALE_BUSY;
    }

    if (quantity == 0)
    {
        return ExecutionStatusCode::INVALID_STATE;
    }

    scale->startExpectation(
        mode,
        quantity,
        commandSerial);
    return ExecutionStatusCode::OK;
}

ExecutionStatusCode ScaleManager::cancelExpectation(uint8_t scaleId)
{
    ScaleUnit *scale = getScale(scaleId);
    if (scale == nullptr)
    {
        return ExecutionStatusCode::INVALID_STATE;
    }

    if (!scale->hasActiveExpectation())
    {
        return ExecutionStatusCode::NO_ACTIVE_EXPECTATION;
    }

    scale->cancelExpectation();
    return ExecutionStatusCode::CANCELED;
}

ExecutionStatusCode ScaleManager::tareScale(uint8_t scaleId)
{
    ScaleUnit *scale = getScale(scaleId);
    if (scale == nullptr)
    {
        return ExecutionStatusCode::INVALID_STATE;
    }

    if (scale->getState() != ScaleState::READY)
    {
        return ExecutionStatusCode::SCALE_BUSY;
    }

    if (!scale->isStable())
    {
        return ExecutionStatusCode::NOT_STABLE;
    }

    esp_err_t err = scale->tare();
    if (err != ESP_OK)
    {
        return ExecutionStatusCode::TARE_TIMEOUT;
    }

    scale->setState(ScaleState::READY);
    return ExecutionStatusCode::OK;
}

ExecutionStatusCode ScaleManager::waitForNewBox(uint8_t scaleId)
{
    ScaleUnit *scale = getScale(scaleId);
    if (scale == nullptr)
    {
        return ExecutionStatusCode::INVALID_STATE;
    }

    if (scale->getState() != ScaleState::READY)
    {
        return ExecutionStatusCode::SCALE_BUSY;
    }

    if (!scale->isStable())
    {
        return ExecutionStatusCode::NOT_STABLE;
    }

    if (!scale->isBoxPresent())
    {
        return ExecutionStatusCode::INVALID_STATE;
    }

    scale->startNewBoxFlow();
    return ExecutionStatusCode::OK;
}