#pragma once

#include "driver/gpio.h"
#include <cstdint>
#include <cstddef>

struct ScaleHardwareConfig
{
    uint8_t id;
    gpio_num_t doutPin;
    gpio_num_t sckPin;
    float scaleFactor;
    float reportDeltaGrams;
};

static constexpr ScaleHardwareConfig SCALE_HARDWARE_CONFIG[] = {
    {1, GPIO_NUM_4, GPIO_NUM_5, 209.48f,50.0f}, //Back L
    {2, GPIO_NUM_6, GPIO_NUM_7, 216.96f,50.0f}, //Front R
};

static constexpr size_t SCALE_COUNT =
    sizeof(SCALE_HARDWARE_CONFIG) / sizeof(SCALE_HARDWARE_CONFIG[0]);