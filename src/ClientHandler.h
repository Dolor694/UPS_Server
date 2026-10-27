#pragma once

#include <string>

class ClientHandler {
private:
public:
    ClientHandler();

    void SendMessage(const std::string& message);

    void SetNick(const std::string& nick);
private:
};
