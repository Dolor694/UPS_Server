#include "ClientHandler.h"

#include "Room.h"
#include "MessageProcessor.h"

ClientHandler::ClientHandler(std::unique_ptr<Connection> connection, const MessageParser& parser, const MessageProcessor& processor) : 
    connection_(std::move(connection)), parser_(parser), processor_(processor), token_(GenerateToken()) {}

ClientState ClientHandler::GetState() const {
    return state_;
}

const std::string& ClientHandler::GetNick() const {
    return nick_;
}

const std::string& ClientHandler::GetToken() const {
    return token_;
}

std::shared_ptr<Room> ClientHandler::GetRoom() const {
    return room_.lock();
}

int ClientHandler::GetPlayerIndex() const {
    return playerIndex_;
}

const Connection& ClientHandler::GetConnection() const {
    return *connection_;
}

Connection& ClientHandler::GetConnection() {
    return *connection_;
}

void ClientHandler::SetState(ClientState state) {
    state_ = state;
}

void ClientHandler::SetNick(const std::string& nick) {
    nick_ = nick;
}

void ClientHandler::SetRoom(std::shared_ptr<Room> room, int playerIndex) {
    room_ = room;
    playerIndex_ = playerIndex;
}

void ClientHandler::ReplaceConnection(std::unique_ptr<Connection> connection) {
    connection_ = std::move(connection);
}

void ClientHandler::ProcessMessage(const std::string& message) {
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
        Logger::Instance().Error(std::string("Internal error: ") + ex.what());
        connection_->Close();
    }
}

void ClientHandler::SendMessage(const std::string& message) {
    connection_->AddToOutput(message);
}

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