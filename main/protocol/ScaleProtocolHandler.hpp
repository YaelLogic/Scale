#pragma once

#include "protocol/ScaleProtocol.hpp"
#include "domain/ScaleManager.hpp"
#include "esp_err.h"
#include <cstddef>
#include <cstdint>

struct ProtocolResult
{
    ParserStatusCode parserStatus;
    ExecutionStatusCode executionStatus;
    bool shouldSendExecutionResponse;
};

class ScaleProtocolHandler
{
public:
    explicit ScaleProtocolHandler(ScaleManager &manager);

    ProtocolResult handleCommand(const ScaleCommand &command);

private:
    ScaleManager &m_manager;

    ParserStatusCode validateCommand(const ScaleCommand &command) const;
    ExecutionStatusCode executeCommand(const ScaleCommand &command);
};