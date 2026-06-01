#pragma once

#include <cstdint>

enum class CommandID : uint8_t
{
    Start = 0x53 // 'S'
};

enum class RunState : uint8_t
{
    IDLE = 0,
    WAITING_FOR_STABLE_TARE = 1,
    MONITORING = 2,
    ERROR = 3
};

enum class ResponseType : uint8_t
{
    ParserResponse = 0x00,
    ExecuteResponse = 0x01,
    DataResponse = 0x02
};

enum class StatusCode : uint8_t
{
    OK = 0x00,
    LEN_COMMAND_INVALID = 0xFF,
    COMMAND_INVALID = 0xFE,
    PARAM_INVALID = 0xFD,
    OUT_OF_MEMORY = 0xFC,
};

enum class WeightStatus : uint8_t
{
    OK = 0,
    CANCELED = 1,
    SCALE_NOT_EMPTY = 2,
    STABILIZATION_TIMEOUT = 3
};