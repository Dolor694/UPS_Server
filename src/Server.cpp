#include "Server.h"


explicit Server::Server(const Config& config) : config_(config) {

}

void Server::Run() {
    listenSocket_ = CreateListenSocket();

    while (!serverStop) {
        std::vector<pollfd> fileDescriptors;
        fileDescriptors.push_back({listenSocket_, POLLIN, 0});

        for (auto& client : clients_) {
            short events = POLLIN;
            if (client->GetConnection().WantsToWrite()) {
                events |= POLLOUT;
            }
            fileDescriptors.push_back({client->GetConnection().GetSocket(), events, 0});
        }

        int ready = poll(fileDescriptors.data(), fileDescriptors.size(), 1000);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            Logger::Instance().Error("poll failed");
            break;
        }

        for (size_t i = 0; i < fileDescriptors.size(); ++i) {
            ClientHandler& client = *clients_[i];

            if (fileDescriptors[i].revents & (POLLIN | POLLHUP | POLLERR)) {
                client.GetConnection().ReadAvailable();
                while (auto line = client.GetConnection().NextLine()) {
                    client.OnLine(*line);
                }
            }
            client.GetConnection().Send();
        }

        if (fileDescriptors[0].revents & POLLIN) {
            AcceptClient();
        }
        RemoveClosed();
    }
}


// PRIVATE FUNCTIONS

int Server::CreateListenSocket() {
    // create the socket IPv4, TCP
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    // configure the adress based on config
    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(config_.port);
    inet_pton(AF_INET, config_.ip.c_str(), &serverAddress.sin_addr);

    // bind the socket
    bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress));

    listen(serverSocket, 5);

    return serverSocket;
}

void Server::AcceptClient() {
    int clientSocket = accept(listenSocket_, nullptr, nullptr);

    if (clientSocket <= 0) {
        close(clientSocket);
        return;
    }

    std::string fullMessage = "The server if full";

    if (clients_.size() >= (config_.maxRooms * 2)) {
        send(clientSocket, (void *)fullMessage.c_str(), fullMessage.size(), 0);
        close(clientSocket);
        return;
    }

    std::unique_ptr<Connection> clientConnection = std::make_unique<Connection>(clientSocket);

    std::unique_ptr<ClientHandler> client = std::make_unique<ClientHandler>(clientConnection, parser_, processor_);

    clients_.push_back(client);
}