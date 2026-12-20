#include "Server.h"
#include "Protocol.h"

/* Constructs the server. */
Server::Server(const Config& config) : config_(config), lobby_(config.maxRooms), processor_(lobby_) {
    clients_.reserve((config_.maxRooms) * 2);
}

/* Runs the server. */
void Server::Run() {
    // create the listen socket
    listenSocket_ = CreateListenSocket();

    // run the server loop until stop signal
    while (!serverStop) {
        std::vector<pollfd> fileDescriptors;
        // 0. index is the listen socket
        fileDescriptors.push_back({listenSocket_, POLLIN, 0});

        // add all clients to poll
        for (auto& client : clients_) {
            short events = POLLIN;
            if (client->GetConnection().WantsToWrite()) {
                events |= POLLOUT;
            }
            fileDescriptors.push_back({client->GetConnection().GetSocket(), events, 0});
        }

        // poll with 1 second timeout
        int ready = poll(fileDescriptors.data(), fileDescriptors.size(), 1000);
        if (ready < 0) {
            // do not react to interupt
            if (errno == EINTR) {
                continue;
            }

            // poll failed
            break;
        }

        // process client sockets
        for (size_t i = 1; i < fileDescriptors.size(); ++i) {
            auto& client = clients_[i - 1];

            // read available data
            if (fileDescriptors[i].revents & (POLLIN | POLLHUP | POLLERR)) {
                client->GetConnection().ReadAvailable();
                // Read all lines
                while (auto line = client->GetConnection().NextLine()) {
                    client->ProcessMessage(*line);
                }
            }
            // send the buffer data
            client->GetConnection().Send();
        }

        // check for client idle time
        auto now = std::chrono::steady_clock::now();
        for (auto cli = clients_.begin(); cli != clients_.end(); ++cli) {
            std::shared_ptr<ClientHandler>& client = *cli;
            std::chrono::milliseconds idleTime = client->GetConnection().IdleFor();

            // reset the ping sent
            if (idleTime < std::chrono::seconds(10)) {
                client->SetPingSent(false);
            }

            // close connection if inactive for too long
            if (idleTime > std::chrono::seconds(40)) {
                client->GetConnection().Close();
                continue;
            }

            // send ping once when inactive for more than 10 seconds
            if (idleTime > std::chrono::seconds(10) && !client->GetPingSent()) {
                client->SendMessage("PING");
                client->SetPingSent(true);
            }

            if (client->GetConnection().WantsToWrite()) {
                client->GetConnection().Send();
            }
        }

        // Check for the disconnected timeouts and remove finished rooms
        for (auto& room : lobby_.GetRooms()) {
            if (room->GetPhase() == RoomState::WAITING_FOR_DISCONNECTED) {
                room->CheckDisconnectTimeout();
            }
            if (room->GetPhase() == RoomState::FINISHED) {
                lobby_.DestroyRoom(room->GetId());
            }
        }

        // accept new client if listen socket is ready
        if (fileDescriptors[0].revents & POLLIN) {
            AcceptClient();
        }

        // remove closed connections
        RemoveClosed();
    }
}


// PRIVATE FUNCTIONS

/* Creates a socket to listen on ip and port. */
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

/* Accepts a new client uppon connection. */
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

    // Create the new connection and place it into the vector
    std::unique_ptr<Connection> clientConnection = std::make_unique<Connection>(clientSocket);
    clients_.emplace_back(std::make_shared<ClientHandler>(std::move(clientConnection), parser_, processor_));
}

/* Removes a client, whose connection has been closed. */
void Server::RemoveClosed() {
    // Remove the closed clients
    for (auto cli = clients_.begin(); cli != clients_.end(); ) {
        if ((*cli)->GetConnection().IsClosed()) {

            // Handle the disconnect in the room
            if (auto room = (*cli)->GetRoom()) {
                if (room->GetPhase() == RoomState::PLAYING) {
                    room->HandleInGameDisconnect(**cli);
                } else {
                    std::shared_ptr<ClientHandler> opponent = room->GetOpponent(**cli);
                    room->HandleDisconnect(**cli);

                    lobby_.DestroyRoom(room->GetId());

                    if (opponent) {
                        opponent->SendMessage(Protocol::Rooms(lobby_.ListRooms()));
                    }
                }
            }
            
            // erase the client from vector
            cli = clients_.erase(cli);
        } else {
            ++cli;
        }
    }
}