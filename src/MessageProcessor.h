#pragma once

#include <functional>
#include <map>
#include <utility>
#include <memory>

#include "ProtocolError.h"
#include "ClientHandler.h"
#include "MessageParser.h"
#include "Lobby.h"

class MessageProcessor {
private:
    using Handler = std::function<ClientState(ClientHandler&, const Message&)>;
    using Key = std::pair<ClientState, MessageType>;

    Lobby& lobby_;
    std::array<ClientState, 8> allStates_;
    std::map<Key, Handler> table_;

public:
    /**
     * @brief Constructs the message processor.
     */
    explicit MessageProcessor(Lobby& lobby);

    /**
     * @brief Handles the message based on the client state.
     * @param client The client who sent the message.
     * @param message Parsed message.
     */
     void HandleMessage(ClientHandler& client, const Message& message) const;


private:
    /**
     * @brief Adds a handler to the table for all states.
     * @param type The message type.
     * @param handler The handler for the message.
     */
    void RegisterInAllStates(MessageType type, Handler handler);
};