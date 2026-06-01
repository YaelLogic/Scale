#pragma once

#include "driver/gpio.h"
#include <cstdint>
#include <cstddef>

struct ScaleHardwareConfig
{
    uint8_t id;
    gpio_num_t doutPin;
    gpio_num_t sckPin;
};

static constexpr ScaleHardwareConfig SCALE_HARDWARE_CONFIG[] = {
    {1, GPIO_NUM_4, GPIO_NUM_5},
    {2, GPIO_NUM_6, GPIO_NUM_7},
};

static constexpr size_t SCALE_COUNT =
    sizeof(SCALE_HARDWARE_CONFIG) / sizeof(SCALE_HARDWARE_CONFIG[0]);