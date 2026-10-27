#pragma once

#include <string>
#include <functional>
#include <unordered_map>
#include <memory>
#include <stdexcept>
#include <utility>
#include <map>

#include "ClientHandler.h"

enum class AutomatState {
    CONNECTED,
    ENTER_NAME,
    LOBBY_LISTING,
    GAME_SETUP,
    SHIP_PLACEMENT,
    WAITING_FOR_OPONENT,
    PLAYING,
    DISCONNECTED
};

// Function template for the router
using messageHandler = std::function<void (std::shared_ptr<ClientHandler>, const std::string&)>;

const std::map<AutomatState, std::map<std::string, AutomatState>> automat = 
{
    {}
};

class MessageProcessor {
private:
    std::unordered_map<std::string, messageHandler> messageHandlerMap_;

public:
    /**
     * @brief Constructs the Message processor class.
     */
    MessageProcessor();

    /**
     * @brief Handles the message based on the message type.
     * @param clientHandler The client handler which called this message.
     * @param message The accepted message.
     */
    void HandleMessage(std::shared_ptr<ClientHandler> clientHandler, const std::string& message) const;

private:

    /**
     * @brief Splits the message to type and the rest of the message.
     * @param message The accepted message.
     * @return A pair of message type and the rest of the message
     */
    std::pair<std::string, std::string> SplitMessage(const std::string& message) const;
};