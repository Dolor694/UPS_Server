#include "MessageProcessor.h"


// PUBLIC FUNCTIONS

MessageProcessor::MessageProcessor() {
    messageHandlerMap_["NICK"] = [](std::shared_ptr<ClientHandler> clientHandler, const std::string& args) {
        if (args.empty()) {
            clientHandler->SendMessage("ERROR|Name cannot be empty");
            return;
        }
        clientHandler->SetNick(args);
        clientHandler->SendMessage("OK");
    };

    messageHandlerMap_["RECONECT"] = [](std::shared_ptr<ClientHandler> clientHandler, const std::string& args) {

    };

    messageHandlerMap_["GAMEMODE"] = [] (std::shared_ptr<ClientHandler> clientHandler, const std::string& args) {

    };

    messageHandlerMap_["SHIPS"] = [] (std::shared_ptr<ClientHandler> clientHandler, const std::string& args) {
         
    };

    messageHandlerMap_["SHOOT"] = [] (std::shared_ptr<ClientHandler> clientHandler, const std::string& args) {
         
    };

    messageHandlerMap_["PING"] = [] (std::shared_ptr<ClientHandler> clientHandler, const std::string& args) {
         
    };

    messageHandlerMap_["QUIT"] = [] (std::shared_ptr<ClientHandler> clientHandler, const std::string& args) {
         
    };
}

void MessageProcessor::HandleMessage(const ClientHandler& clientHandler, const std::string& message) const {
    std::pair<std::string, std::string> splitMessage;

    try {
        splitMessage = MessageParser::SplitMessage(message);
    }
    catch (std::invalid_argument& ex) {
        // Rethrow the exception, client handles the exceptions.
        throw;
    }

    // find the message type in the map
    auto type = messageHandlerMap_.find(splitMessage.first);
    if (type == messageHandlerMap_.end()) {
        throw std::invalid_argument("Unknown message type!");
    } 
    else {
        // call the handle function for the message
        type->second(clientHandler, splitMessage.second);
    }
}

// PRIVATE FUNCTIONS

