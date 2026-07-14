#pragma once

#include <cstdint>

enum class CommandID : uint8_t
{
    INITIALIZE = 0x49,              // 'I'
    EXPECT_WEIGHT = 0x57,           // 'W'
    CANCEL_EXPECTATION = 0x43,      // 'C'
    TARE = 0x54,                    // 'T'
    WAIT_FOR_NEW_BOX = 0x42,        // 'B'
    GET_STATUS = 0x51,              // 'Q'
    GET_SYSTEM_INFO = 0x4F          // 'O'
};

enum class ScaleState : uint8_t
{
    OFFLINE = 0,
    INITIALIZING = 1,
    IDLE = 2,
    READY = 3,
    WAITING_FOR_WEIGHT = 4,
    MONITORING = 5,
    WAITING_FOR_NEW_BOX = 6,
    ERROR = 7
};

enum class ResponseType : uint8_t
{
    ParserResponse = 0x00,
    ExecutionResponse = 0x01,
    EventResponse = 0x02
};

enum class ParserStatusCode : uint8_t
{
    OK = 0,
    LEN_COMMAND_INVALID = 1,
    COMMAND_INVALID = 2,
    PARAM_INVALID = 3,
    OUT_OF_MEMORY = 4,
    NOT_SUPPORTED = 5
};

enum class ExecutionStatusCode : uint8_t
{
    OK = 0,
    CANCELED = 1,
    SENSOR_FAILURE = 2,
    NOT_STABLE = 3,
    TARE_TIMEOUT = 4,
    EXPECTATION_TIMEOUT = 5,
    INVALID_STATE = 6,
    SCALE_BUSY = 7,
    NO_ACTIVE_EXPECTATION = 8,
    OVERLOAD = 9,
    INTERNAL_ERROR = 10
};

enum class EventType : uint8_t
{
    WEIGHT_ADDED = 1,
    WEIGHT_REMOVED = 2,
    UNEXPECTED_WEIGHT_CHANGE = 3,
    BOX_REMOVED = 4,
    NEW_BOX_READY = 5,
    TARE_COMPLETED = 6,
    SCALE_READY = 7,
    SCALE_ERROR = 8
};

enum class ExpectMode : uint8_t
{
    ADD = 1,
    REMOVE = 2
};

enum class NewBoxStage : uint8_t
{
    NONE = 0,
    WAITING_FOR_REMOVAL = 1,
    WAITING_FOR_PLACEMENT = 2
};

struct ScaleCommand
{
    uint8_t address;
    uint8_t serial;
    CommandID commandId;
    uint8_t payload[8];
    uint8_t payloadLength;
};