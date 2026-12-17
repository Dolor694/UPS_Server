#include "ClientHandler.h"

#include "Room.h"
#include "MessageProcessor.h"

/* Constructs the client handler */
ClientHandler::ClientHandler(std::unique_ptr<Connection> connection, const MessageParser& parser, const MessageProcessor& processor) : 
    connection_(std::move(connection)), parser_(parser), processor_(processor), token_(GenerateToken()) {}

/* Gets the state of the client. */
ClientState ClientHandler::GetState() const {
    return state_;
}

/* Gets the nick of the player. */
const std::string& ClientHandler::GetNick() const {
    return nick_;
}

/* Gets the player's token. */
const std::string& ClientHandler::GetToken() const {
    return token_;
}

/* Gets the room the player is in. (nullptr = player is in lobby) */
std::shared_ptr<Room> ClientHandler::GetRoom() const {
    if (room_.expired()) {
        return nullptr;
    }

    return room_.lock();
}

/* Gets the players index. */
int ClientHandler::GetPlayerIndex() const {
    return playerIndex_;
}

/* Gets the players connection as const. */
const Connection& ClientHandler::GetConnection() const {
    return *connection_;
}

/* Gets the players connection. */
Connection& ClientHandler::GetConnection() {
    return *connection_;
}

/* Sets the client state. */
void ClientHandler::SetState(ClientState state) {
    state_ = state;
}

/* Sets the nick of the player. */
void ClientHandler::SetNick(const std::string& nick) {
    nick_ = nick;
}

/* Sets the room of the player and his respective index. */
void ClientHandler::SetRoom(std::shared_ptr<Room> room, int playerIndex) {
    room_ = room;
    playerIndex_ = playerIndex;
}

/* Replaces the players connection after reconnection. */
void ClientHandler::ReplaceConnection(std::unique_ptr<Connection> connection) {
    connection_ = std::move(connection);
}

/* Processes one message from the client. */
void ClientHandler::ProcessMessage(const std::string& message) {
    Logger::Instance().Debug("RX [" + nick_ + "|fd=" + std::to_string(connection_->GetSocket()) +
                       "|state=" + std::to_string(static_cast<int>(state_)) + "]: " +
                       parser_.SanitizeMessage(message));

    wasPingSent_ = false;

    // parse and process the message
    try {
        Message parsedMessage = parser_.ParseMessage(message);
        processor_.HandleMessage(*this, parsedMessage);
    }
    // catch incorrect messages
    catch (const ProtocolError& e) {
        std::string whatHappened = e.what(); 

        // log the message and send error to the user
        Logger::Instance().Warn(nick_ + ": " + whatHappened + " [" + parser_.SanitizeMessage(message) + "]");
        SendMessage("ERROR|" + whatHappened);

        ++invalidCount_;

        // disconnect user if they sent too many wrong mesages
        if (invalidCount_ >= maxInvalid) {
            Logger::Instance().Warn(nick_ + " disconnected: too many invalid messages");
            connection_->CloseAfterSend();
        }
    }
    // failsafe against any unexpected exceptions
    catch (const std::exception& ex) {
        Logger::Instance().Error("Internal error for [" + nick_ + "|fd=" +
                           std::to_string(connection_->GetSocket()) +
                           "|state=" + std::to_string(static_cast<int>(state_)) + "]: " + ex.what());
        connection_->Close();
    }
}

/* Puts the message to the queue of the connection layer. */
void ClientHandler::SendMessage(const std::string& message) {
    Logger::Instance().Debug("TX [" + nick_ + "|fd=" + std::to_string(connection_->GetSocket()) + "]: " + message);
    connection_->AddToOutput(message);
}

/* Generates a random token for the player. */
std::string ClientHandler::GenerateToken() {
    // generates a random number
    static thread_local std::mt19937_64 rng{
        std::random_device{}()
    };

    // all allowed characters
    static const char hex[] = "0123456789abcdef";

    std::string token;

    for (int i = 0; i < 16; ++i) {
        token += hex[rng() % 16];
    }

    return token;
}