#include "ScaleUnit.hpp"

#include <cmath>

ScaleUnit::ScaleUnit(
    uint8_t id,
    gpio_num_t doutPin,
    gpio_num_t sckPin)
    : m_id(id),
      m_scaleService(doutPin, sckPin),
      m_runState(RunState::IDLE),
      m_hasLastSentWeight(false),
      m_lastSentWeight(0.0f)
{
}

esp_err_t ScaleUnit::init()
{
    m_runState = RunState::IDLE;
    m_hasLastSentWeight = false;
    m_lastSentWeight = 0.0f;
    return m_scaleService.init();
}

esp_err_t ScaleUnit::update()
{
    esp_err_t err = m_scaleService.update();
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
}

esp_err_t ScaleUnit::tare()
{
    esp_err_t err = m_scaleService.tare();
    if (err == ESP_OK)
    {
        m_hasLastSentWeight = false;
        m_lastSentWeight = 0.0f;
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
