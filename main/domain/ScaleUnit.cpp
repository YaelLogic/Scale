#include "ScaleUnit.hpp"

ScaleUnit::ScaleUnit(
    uint8_t id,
    gpio_num_t doutPin,
    gpio_num_t sckPin,
    float scaleFactor,
    float reportDeltaGrams)
    : m_id(id),
      m_scaleService(doutPin, sckPin, scaleFactor),
      m_state(ScaleState::OFFLINE),
      m_expectationActive(false),
      m_expectMode(ExpectMode::ADD),
      m_expectedQuantity(0),
      m_expectationStartTimeUs(0),
      m_expectationSerial(0),
      m_hasLastSentWeight(false),
      m_lastSentWeight(0.0f),
      m_movementDetected(false),
      m_newBoxStage(NewBoxStage::NONE),
      m_boxPresent(false),
      m_reportDeltaGrams(reportDeltaGrams)
{
}

esp_err_t ScaleUnit::init()
{
    m_state = ScaleState::INITIALIZING;

    m_expectationActive = false;
    m_expectMode = ExpectMode::ADD;
    m_expectedQuantity = 0;
    m_expectationStartTimeUs = 0;
    m_expectationSerial = 0;
    m_hasLastSentWeight = false;
    m_lastSentWeight = 0.0f;
    m_movementDetected = false;
    m_newBoxStage = NewBoxStage::NONE;
    m_boxPresent = false;

    esp_err_t err = m_scaleService.init();
    if (err != ESP_OK)
    {
        m_state = ScaleState::ERROR;
        return err;
    }

    m_state = ScaleState::IDLE;
    return ESP_OK;
}

esp_err_t ScaleUnit::update()
{
    esp_err_t err = m_scaleService.update(m_id);
    if (err != ESP_OK)
    {
        m_state = ScaleState::ERROR;
        return err;
    }

    return ESP_OK;
}

esp_err_t ScaleUnit::tare()
{
    esp_err_t err = m_scaleService.tare();
    if (err != ESP_OK)
    {
        m_state = ScaleState::ERROR;
        return err;
    }

    m_hasLastSentWeight = false;
    m_lastSentWeight = 0.0f;
    m_movementDetected = false;

    return ESP_OK;
}

esp_err_t ScaleUnit::initializeWithBox()
{
    if (!isStable())
    {
        return ESP_ERR_INVALID_STATE;
    }

    m_state = ScaleState::INITIALIZING;

    esp_err_t err = tare();
    if (err != ESP_OK)
    {
        m_state = ScaleState::ERROR;
        return err;
    }

    m_boxPresent = true;
    m_newBoxStage = NewBoxStage::NONE;

    m_expectationActive = false;
    m_expectedQuantity = 0;
    m_expectationStartTimeUs = 0;
    m_expectationSerial = 0;

    m_state = ScaleState::READY;
    return ESP_OK;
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

ScaleState ScaleUnit::getState() const
{
    return m_state;
}

void ScaleUnit::setState(ScaleState state)
{
    m_state = state;
}

void ScaleUnit::startExpectation(
    ExpectMode mode,
    uint16_t quantity,
    uint8_t commandSerial)
{
    m_expectationActive = true;
    m_expectMode = mode;
    m_expectedQuantity = quantity;
    m_expectationStartTimeUs = esp_timer_get_time();
    m_expectationSerial = commandSerial;
    m_state = ScaleState::WAITING_FOR_WEIGHT;

    // המשקל הנוכחי הוא נקודת ההתחלה של הציפייה.
    // כך נזהה את השינוי שבוצע לאחר קבלת EXPECT_WEIGHT.
    m_lastSentWeight = getWeight();
    m_hasLastSentWeight = true;

    m_movementDetected = false;
}

ExpectMode ScaleUnit::getExpectMode() const
{
    return m_expectMode;
}

uint16_t ScaleUnit::getExpectedQuantity() const
{
    return m_expectedQuantity;
}

void ScaleUnit::cancelExpectation()
{
    m_expectationActive = false;
    m_expectedQuantity = 0;
    m_expectationStartTimeUs = 0;
    m_state = ScaleState::READY;
    m_movementDetected = false;
}

bool ScaleUnit::hasActiveExpectation() const
{
    return m_expectationActive;
}

void ScaleUnit::startNewBoxFlow()
{
    m_expectationActive = false;
    m_expectedQuantity = 0;
    m_expectationStartTimeUs = 0;

    m_state = ScaleState::WAITING_FOR_NEW_BOX;
    m_newBoxStage = NewBoxStage::WAITING_FOR_REMOVAL;

    // שומרים את המשקל הנוכחי כדי לזהות שהקרטון הישן הוסר.
    m_lastSentWeight = getWeight();
    m_hasLastSentWeight = true;

    m_movementDetected = false;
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

void ScaleUnit::clearLastSentWeight()
{
    m_hasLastSentWeight = false;
    m_lastSentWeight = 0.0f;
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

int64_t ScaleUnit::getExpectationStartTimeUs() const
{
    return m_expectationStartTimeUs;
}

uint8_t ScaleUnit::getExpectationSerial() const
{
    return m_expectationSerial;
}

NewBoxStage ScaleUnit::getNewBoxStage() const
{
    return m_newBoxStage;
}

void ScaleUnit::markOldBoxRemoved()
{
    m_boxPresent = false;
    m_newBoxStage = NewBoxStage::WAITING_FOR_PLACEMENT;

    // המשקל הריק הוא נקודת הבסיס להנחת הקרטון החדש.
    m_lastSentWeight = getWeight();
    m_hasLastSentWeight = true;

    m_movementDetected = false;
}

void ScaleUnit::completeNewBoxFlow()
{
    m_boxPresent = true;
    m_newBoxStage = NewBoxStage::NONE;
    m_state = ScaleState::READY;

    m_expectationActive = false;
    m_expectedQuantity = 0;
    m_expectationStartTimeUs = 0;

    m_hasLastSentWeight = false;
    m_lastSentWeight = 0.0f;
    m_movementDetected = false;
}

bool ScaleUnit::isBoxPresent() const
{
    return m_boxPresent;
}

void ScaleUnit::setBoxPresent(bool present)
{
    m_boxPresent = present;
}