#pragma once 

#include <vector>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <poll.h>
#include <csignal>

#include "ClientHandler.h"
#include "Lobby.h"
#include "MessageProcessor.h"

extern volatile sig_atomic_t serverStop;

/* A structure representing the configuration of the server */
struct Config {
    std::string ip;
    int port;
    int maxRooms;
};

class Server {
private:
    Config config_;
    int listenSocket_ = -1;
    Lobby lobby_;
    MessageParser parser_;
    MessageProcessor processor_;
    std::vector<std::unique_ptr<ClientHandler>> clients_;

public:
    /**
     * @brief Constructs the server.
     * @param config The configuration of the server
     */
    explicit Server(const Config& config);

    /**
     * @brief Runs the server.
     */
    void Run();


private:

    /**
     * @brief Creates a socket to listen on ip and port.
     */
    int CreateListenSocket();

    /**
     * @brief Accepts a new client uppon connection.
     */
    void AcceptClient();

    /**
     * @brief Removes a client, whose connection has been closed.
     */
    void RemoveClosed();
};