#include "MessageProcessor.h"


// PUBLIC FUNCTIONS

void MessageProcessor::HandleMessage(std::shared_ptr<ClientHandler> clientHandler, const std::string& message) const {
    std::pair<std::string, std::string> splitMessage;

    try {
        splitMessage = SplitMessage(message);
    }
    catch (std::invalid_argument& ex) {
        // Rethrow the exception, client handles the exceptions.
        throw;
    }

    // find the message type in the map
    auto type = messageHandlerMap.find(splitMessage.first);
    if (type == messageHandlerMap.end()) {
        throw std::invalid_argument("Unknown message type!");
    } 
    else {
        // call the handle function for the message
        type->second(clientHandler, splitMessage.second);
    }
}

// PRIVATE FUNCTIONS

std::pair<std::string, std::string> MessageProcessor::SplitMessage(const std::string& message) const {
    if (message.empty()) {
        throw std::invalid_argument("Empty message!");
    }

    size_t position = message.find('|');

    // If no '|' is find, the message is just the type.
    if (position == std::string::npos) {
        return std::pair(message, "");
    }

    // extract the message type
    std::string messageType = message.substr(0, position);

    // extract the rest of the message
    std::string cutMessage = message.substr(position + 1);

    return std::pair(messageType, cutMessage);
}