#include "ScaleProtocolHandler.hpp"

ScaleProtocolHandler::ScaleProtocolHandler(ScaleManager &manager)
    : m_manager(manager)
{
}

ProtocolResult ScaleProtocolHandler::handleCommand(const ScaleCommand &command)
{
    ProtocolResult result = {};
    result.parserStatus = validateCommand(command);
    result.executionStatus = ExecutionStatusCode::OK;
    result.shouldSendExecutionResponse = false;

    if (result.parserStatus != ParserStatusCode::OK)
    {
        return result;
    }

    result.executionStatus = executeCommand(command);
    result.shouldSendExecutionResponse = true;

    return result;
}

ParserStatusCode ScaleProtocolHandler::validateCommand(const ScaleCommand &command) const
{
    switch (command.commandId)
    {
    case CommandID::INITIALIZE:
    case CommandID::GET_STATUS:
    case CommandID::GET_SYSTEM_INFO:
        if (command.payloadLength != 0)
        {
            return ParserStatusCode::PARAM_INVALID;
        }
        return ParserStatusCode::OK;

    case CommandID::EXPECT_WEIGHT:
    {
        if (command.payloadLength != 4)
        {
            return ParserStatusCode::PARAM_INVALID;
        }

        uint8_t mode = command.payload[1];
        if (mode != static_cast<uint8_t>(ExpectMode::ADD) &&
            mode != static_cast<uint8_t>(ExpectMode::REMOVE))
        {
            return ParserStatusCode::PARAM_INVALID;
        }

        uint16_t quantity =
            (static_cast<uint16_t>(command.payload[2]) << 8) |
            static_cast<uint16_t>(command.payload[3]);

        if (quantity == 0)
        {
            return ParserStatusCode::PARAM_INVALID;
        }

        return ParserStatusCode::OK;
    }

    case CommandID::CANCEL_EXPECTATION:
    case CommandID::TARE:
    case CommandID::WAIT_FOR_NEW_BOX:
        if (command.payloadLength != 1)
        {
            return ParserStatusCode::PARAM_INVALID;
        }
        return ParserStatusCode::OK;

    default:
        return ParserStatusCode::COMMAND_INVALID;
    }
}

ExecutionStatusCode ScaleProtocolHandler::executeCommand(const ScaleCommand &command)
{
    switch (command.commandId)
    {
    case CommandID::INITIALIZE:
        return m_manager.initializeAll();

    case CommandID::EXPECT_WEIGHT:
    {
        uint8_t scaleId = command.payload[0];
        ExpectMode mode = static_cast<ExpectMode>(command.payload[1]);
        uint16_t quantity =
            (static_cast<uint16_t>(command.payload[2]) << 8) |
            static_cast<uint16_t>(command.payload[3]);

        return m_manager.expectWeight(
            scaleId,
            mode,
            quantity,
            command.serial);
    }

    case CommandID::CANCEL_EXPECTATION:
        return m_manager.cancelExpectation(command.payload[0]);

    case CommandID::TARE:
        return m_manager.tareScale(command.payload[0]);

    case CommandID::WAIT_FOR_NEW_BOX:
        return m_manager.waitForNewBox(command.payload[0]);

    case CommandID::GET_STATUS:
    case CommandID::GET_SYSTEM_INFO:
        return ExecutionStatusCode::OK;

    default:
        return ExecutionStatusCode::INTERNAL_ERROR;
    }
}