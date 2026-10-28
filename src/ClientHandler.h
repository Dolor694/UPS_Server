#pragma once

#include <memory>
#include <string>

#include "Connection.h"

enum class ClientState{

};

class ClientHandler {
private:
    std::shared_ptr<Connection> connection_;
    std::string playerNick_;
    ClientState state_;
    int numberOfMisstakes_;

    
public:
    ClientHandler();

    void SendMessage(const std::string& message) const;

    void SetNick(const std::string& nick);
private:
};
