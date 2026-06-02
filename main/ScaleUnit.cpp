#include "ScaleUnit.hpp"

#include <cmath>

ScaleUnit::ScaleUnit(
    uint8_t id,
    gpio_num_t doutPin,
    gpio_num_t sckPin,
    float scaleFactor,
    float reportDeltaGrams)
    : m_id(id),
      m_scaleService(doutPin, sckPin, scaleFactor),
      m_runState(RunState::IDLE),
      m_hasLastSentWeight(false),
      m_lastSentWeight(0.0f),
      m_movementDetected(false),
      m_reportDeltaGrams(reportDeltaGrams)
{
}

esp_err_t ScaleUnit::init()
{
    m_runState = RunState::IDLE;
    m_hasLastSentWeight = false;
    m_lastSentWeight = 0.0f;
    m_movementDetected = false;
    return m_scaleService.init();
}

esp_err_t ScaleUnit::update()
{
    esp_err_t err = m_scaleService.update(m_id);
    if (err != ESP_OK)
    {
        return err;
    }

    return ESP_OK;
}

void ScaleUnit::startTareFlow()
{
    m_runState = RunState::WAITING_FOR_STABLE_TARE;
    m_hasLastSentWeight = false;
    m_lastSentWeight = 0.0f;
    m_movementDetected = false;
}

esp_err_t ScaleUnit::tare()
{
    esp_err_t err = m_scaleService.tare();
    if (err == ESP_OK)
    {
        m_hasLastSentWeight = false;
        m_lastSentWeight = 0.0f;
        m_movementDetected = false;
    }
    else
    {
        m_runState = RunState::ERROR;
    }

    return err;
}

float ScaleUnit::getWeight() const
{
    return m_scaleService.getWeight();
}

bool ScaleUnit::isStable() const
{
    return m_scaleService.isStable();
}

bool ScaleUnit::isEmpty() const
{
    return m_scaleService.isEmpty();
}

uint8_t ScaleUnit::getId() const
{
    return m_id;
}

RunState ScaleUnit::getRunState() const
{
    return m_runState;
}

void ScaleUnit::setRunState(RunState runState)
{
    m_runState = runState;
}

bool ScaleUnit::hasLastSentWeight() const
{
    return m_hasLastSentWeight;
}

float ScaleUnit::getLastSentWeight() const
{
    return m_lastSentWeight;
}

void ScaleUnit::setLastSentWeight(float weight)
{
    m_lastSentWeight = weight;
    m_hasLastSentWeight = true;
}

bool ScaleUnit::hasMovementDetected() const
{
    return m_movementDetected;
}

void ScaleUnit::markMovementDetected()
{
    m_movementDetected = true;
}

void ScaleUnit::clearMovementDetected()
{
    m_movementDetected = false;
}

float ScaleUnit::getReportDeltaGrams() const
{
    return m_reportDeltaGrams;
}
