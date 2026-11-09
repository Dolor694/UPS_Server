#include "MessageProcessor.h"

#include "Protocol.h"

#include <variant>

MessageProcessor::MessageProcessor() {
    // Fill the states
    allStates_ = {
        ClientState::AWAIT_HELLO,
        ClientState::AWAIT_NICK,
        ClientState::LOBBY,
        ClientState::GAME_SETUP,
        ClientState::WAITING_FOR_SETUP,
        ClientState::SHIP_PLACEMENT,
        ClientState::WAITING_FOR_OPONENT,
        ClientState::PLAYING
    };

    table_[{ClientState::AWAIT_HELLO, MessageType::HELLO}] = [](ClientHandler& client, const Message& message) {
        client.SendMessage(Protocol::Welcome(client.GetToken()));
        return ClientState::AWAIT_NICK;
    };

    table_[{ClientState::AWAIT_NICK, MessageType::NICK}] = [](ClientHandler& client, const Message& message) {
        std::string nick = std::get<NickMessage>(message.data).nick;
        client.SetNick(nick);
        client.SendMessage(Protocol::Ok());
        return ClientState::LOBBY;
    };

    table_[{ClientState::LOBBY, MessageType::ROOMLIST}] = [](ClientHandler& client, const Message& message){
        //TODO:
        return ClientState::LOBBY;
    };

    table_[{ClientState::LOBBY, MessageType::CREATE}] = [](ClientHandler& client, const Message& message){
        //TODO:
        return ClientState::WAITING_FOR_OPONENT;
    };

    table_[{ClientState::LOBBY, MessageType::JOIN}] = [](ClientHandler& client, const Message& message){
        //TODO:
    };
}

void MessageProcessor::HandleMessage(ClientHandler& client, const Message& message) const {
    auto foundHandler = table_.find({client.GetState(), message.type});

    if (foundHandler == table_.end()) {
        throw ProtocolError(ErrorCode::WRONG_STATE, "Message not allowed in this state");
    }

    ClientState newState = foundHandler->second(client, message);
    client.SetState(newState);
}

void MessageProcessor::RegisterInAllStates(MessageType type, Handler handler) {
    for (ClientState state : allStates_) {
        table_[{state, type}] = handler;
    }
}