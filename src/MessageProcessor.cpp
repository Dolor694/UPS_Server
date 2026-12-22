#include "MessageProcessor.h"

#include "Protocol.h"

#include <variant>
#include <stdexcept>

/* Constructs the message processor. */
MessageProcessor::MessageProcessor(Lobby& lobby) : lobby_(lobby) {
    // Fill the states
    allStates_ = {
        ClientState::AWAIT_HELLO,
        ClientState::AWAIT_NICK,
        ClientState::LOBBY,
        ClientState::GAME_SETUP,
        ClientState::WAITING_FOR_SETUP,
        ClientState::SHIP_PLACEMENT,
        ClientState::WAITING_FOR_OPPONENT,
        ClientState::PLAYING
    };

    // Register the handlers for incoming messages

    /* Processes the hello message */
    table_[{ClientState::AWAIT_HELLO, MessageType::HELLO}] = [](ClientHandler& client, const Message& message) {
        Logger::Instance().Info("HELLO by [" + client.GetNick() + "]");
        // send welcome message with token
        client.SendMessage(Protocol::Welcome(client.GetToken()));
        return ClientState::AWAIT_NICK;
    };

    /* Processes the reconnect message */
    table_[{ClientState::AWAIT_HELLO, MessageType::RECONNECT}] = [this](ClientHandler& client, const Message& message) {
        std::string token = std::get<ReconnectMessage>(message.data).token;
        
        // find the room by the token
        std::shared_ptr<Room> room = this->lobby_.FindRoomByToken(token);
        if (!room) {
            Logger::Instance().Warn("RECONNECT rejected for [" + client.GetNick() + "]: invalid or expired token");
            throw ProtocolError(ErrorCode::BAD_VALUE, "Invalid or expired reconnect token");
        }

        // handle the reconnect
        room->HandleReconnect(client.shared_from_this(), token);
        Logger::Instance().Info("RECONNECT by [" + client.GetNick() + "] room=" + std::to_string(room->GetId()));

        // return to the playing state
        return ClientState::PLAYING;
    };

    /* Processes the nick message */
    table_[{ClientState::AWAIT_NICK, MessageType::NICK}] = [this](ClientHandler& client, const Message& message) {
        // set the nick
        std::string nick = std::get<NickMessage>(message.data).nick;
        client.SetNick(nick);
        Logger::Instance().Info("NICK set to [" + client.GetNick() + "]");
        // send confirmation and room list to the client, move to lobby
        client.SendMessage(Protocol::Ok());
        client.SendMessage(Protocol::Rooms(this->lobby_.ListRooms()));
        return ClientState::LOBBY;
    };

    /* Processes the roomlist message */
    table_[{ClientState::LOBBY, MessageType::ROOMLIST}] = [this](ClientHandler& client, const Message& message) {
        // send current rooms list
        std::vector<RoomInfo> rooms = this->lobby_.ListRooms();
        Logger::Instance().Info("ROOMLIST requested by [" + client.GetNick() + "] rooms=" + std::to_string(rooms.size()));
        client.SendMessage(Protocol::Rooms(rooms));
        return ClientState::LOBBY;
    };

    /* Processes the create room message */
    table_[{ClientState::LOBBY, MessageType::CREATE}] = [this](ClientHandler& client, const Message& message) {
        // create a room with the client as owner
        std::shared_ptr<Room> room = this->lobby_.CreateRoom(client.shared_from_this());
        
        Logger::Instance().Info("CREATE by [" + client.GetNick() + "] room=" + std::to_string(room->GetId()));
        client.SendMessage(Protocol::Ok());
        return ClientState::GAME_SETUP;
    };

    /* Processes the join request */
    table_[{ClientState::LOBBY, MessageType::JOIN}] = [this](ClientHandler& client, const Message& message) {
        int roomId = std::get<JoinMessage>(message.data).roomNumber;

        // join the specified room
        try {
            this->lobby_.JoinRoom(roomId, client.shared_from_this());
        } catch (const ProtocolError& e) {
            Logger::Instance().Warn("JOIN by [" + client.GetNick() + "] room=" + std::to_string(roomId) +
                                    " rejected: " + e.what());
            client.SendMessage(Protocol::Error(e.GetCode(), e.what()));
            return ClientState::LOBBY;
        }

        Logger::Instance().Info("JOIN by [" + client.GetNick() + "] room=" + std::to_string(roomId));
        client.SendMessage(Protocol::Ok());

        // notify opponent about the joined player
        std::shared_ptr<Room> room = client.GetRoom();
        std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);
        if (opponent) {
            opponent->SendMessage(Protocol::OpponentJoined(client.GetNick()));
        }

        return ClientState::WAITING_FOR_SETUP;
    };

    /* Processes the quit message */
    table_[{ClientState::WAITING_FOR_SETUP, MessageType::QUIT}] = [this](ClientHandler& client, const Message& message) {
        Logger::Instance().Info("QUIT by [" + client.GetNick() + "] state=WAITING_FOR_SETUP");
        client.SendMessage(Protocol::Ok());

        std::shared_ptr<Room> room = client.GetRoom();
        if (room) {
            std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);
            if (opponent) {
                // Notify the opponent that the other player left the room
                opponent->SendMessage(Protocol::DisconnectLeft());
                opponent->SetState(ClientState::LOBBY);
                opponent->SendMessage(Protocol::Rooms(this->lobby_.ListRooms()));
            }

            // Destroy the room
            int roomId = room->GetId();
            this->lobby_.DestroyRoom(roomId);
            
            client.SetRoom(nullptr, -1);
        }

        // Send the updated room list to the leaving client and return to lobby
        client.SendMessage(Protocol::Rooms(this->lobby_.ListRooms()));
        return ClientState::LOBBY;
    };

    /* Processes the game setup message */
    table_[{ClientState::GAME_SETUP, MessageType::GAMEMODE}] = [](ClientHandler& client, const Message& message) {
        GamemodeMessage gamemode = std::get<GamemodeMessage>(message.data);

        std::shared_ptr<Room> room = client.GetRoom();
        if (!room->GetOpponent(client)) {
            Logger::Instance().Warn("GAMEMODE by [" + client.GetNick() + "] rejected: not enough players");
            client.SendMessage(Protocol::Error(ErrorCode::WRONG_STATE, std::string("Not enough players in the room")));
            return ClientState::GAME_SETUP;
        }

        room->SetGamemode(client, gamemode);
        Logger::Instance().Info("GAMEMODE by [" + client.GetNick() + "] demo=" +
                                std::to_string(gamemode.demo) + " room=" + std::to_string(room->GetId()));

        std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);

        client.SendMessage(Protocol::Lobby(false));
        if (opponent) {
            opponent->SendMessage(Protocol::Lobby(false));
            opponent->SetState(ClientState::SHIP_PLACEMENT);
        }

        return ClientState::SHIP_PLACEMENT;
    };

    /* Processes the quit message during the setup */
    table_[{ClientState::GAME_SETUP, MessageType::QUIT}] = [this](ClientHandler& client, const Message& message) {
        Logger::Instance().Info("QUIT by [" + client.GetNick() + "] state=GAME_SETUP");
        client.SendMessage(Protocol::Ok());

        std::shared_ptr<Room> room = client.GetRoom();
        if (room) {
            std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);
            if (opponent) {
                // Notify the opponent that the other player left the room
                opponent->SendMessage(Protocol::DisconnectLeft());
                opponent->SetState(ClientState::LOBBY);
                opponent->SendMessage(Protocol::Rooms(this->lobby_.ListRooms()));
            }

            // Destroy the room
            int roomId = room->GetId();
            this->lobby_.DestroyRoom(roomId);
            
            client.SetRoom(nullptr, -1);
        }

        // Send the updated room list to the leaving client and return to lobby
        client.SendMessage(Protocol::Rooms(this->lobby_.ListRooms()));
        return ClientState::LOBBY;
    };

    /* Processes the ship placement message */
    table_[{ClientState::SHIP_PLACEMENT, MessageType::SHIPS}] = [](ClientHandler& client, const Message& message) {
        ShipsMessage ships = std::get<ShipsMessage>(message.data);

        std::shared_ptr<Room> room = client.GetRoom();


        try {
            room->SetShips(client, ships);
        } catch (const ProtocolError& e) {
            Logger::Instance().Warn("SHIPS by [" + client.GetNick() + "] rejected: " + e.what());
            client.SendMessage(Protocol::Error(e.GetCode(), e.what()));
            return ClientState::SHIP_PLACEMENT;
        }

        if (room->AreAllShipsSet()) {
            Logger::Instance().Info("SHIPS by [" + client.GetNick() + "] complete; starting game room=" +
                                    std::to_string(room->GetId()));
            std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);


            // check if the starting player is the client sending the message
            bool startingCli = (room->GetStartingPlayer() == client.shared_from_this());

            bool isDemo = room->IsGameDemo();

            // send the start messages to both players
            client.SendMessage(Protocol::Start(startingCli));

            if (opponent) {
                opponent->SendMessage(Protocol::Start(!startingCli));

                if (isDemo) {
                    client.SendMessage(Protocol::DemoShips(room, opponent));
                    opponent->SendMessage(Protocol::DemoShips(room, client.shared_from_this()));
                }

                opponent->SetState(ClientState::PLAYING);
            }
            
            return ClientState::PLAYING;
        }

        Logger::Instance().Info("SHIPS by [" + client.GetNick() + "] accepted ships=" +
                                std::to_string(ships.ships.size()));
        client.SendMessage(Protocol::Ok());
        return ClientState::SHIP_PLACEMENT;
    };

    /* Processes the shot message */
    table_[{ClientState::PLAYING, MessageType::SHOOT}] = [this](ClientHandler& client, const Message& message) {
        ShootMessage shootMessage = std::get<ShootMessage>(message.data);
        std::shared_ptr<Room> room = client.GetRoom();
        if (!room) {
            throw ProtocolError(ErrorCode::WRONG_STATE, "Client is not in a room");
        }

        std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);

        // execute the shot
        ShotReport report = room->Shoot(client, shootMessage);

        Logger::Instance().Info("SHOOT by [" + client.GetNick() + "] type=" +
                       Protocol::ToString(shootMessage.type) +
                       " coord=" + Protocol::ToString(shootMessage.coord) +
                       " outcome=" + std::to_string(static_cast<int>(report.outcome)) +
                       " tiles=" + std::to_string(report.tiles.size()) +
                       " sunk=" + std::to_string(report.sunkShips.size()));

        // send update messages to both players
        client.SendMessage(Protocol::Update(report, false));
        if (opponent) {
            opponent->SendMessage(Protocol::Update(report, true));
        }

        // send current cooldowns
        client.SendMessage(Protocol::Cooldowns(room->GetGameContext()->GetCooldowns(client.GetPlayerIndex())));

        // check if the game has ended
        if (room->IsGameOver()) {
            // determine win/lose status for both players
            client.SendMessage(Protocol::Over(true));
            if (opponent) {
                opponent->SendMessage(Protocol::Over(false));
            }

            // Reset the room for a rematch and transition both players back to game setup phase
            room->ResetGame();
            
            client.SetState(ClientState::GAME_SETUP);
            if (opponent) {
                opponent->SetState(ClientState::GAME_SETUP);
            }

            return ClientState::GAME_SETUP; 
        }

        // end turn and notify players about the next turn
        room->GetGameContext()->EndTurn();

        client.SendMessage(Protocol::Turn(false));
        if (opponent) {
            opponent->SendMessage(Protocol::Turn(true));
        }

        return ClientState::PLAYING;
    };

    /* Processes the quit message during the game */
    table_[{ClientState::PLAYING, MessageType::QUIT}] = [this](ClientHandler& client, const Message& message) {
        Logger::Instance().Info("QUIT by [" + client.GetNick() + "] state=PLAYING");
        client.SendMessage(Protocol::Ok());

        std::shared_ptr<Room> room = client.GetRoom();
        if (room) {
            std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);

            if (opponent) {
                opponent->SendMessage(Protocol::DisconnectLeft());
                opponent->SendMessage(Protocol::Over(true));
                opponent->SetState(ClientState::LOBBY);
                opponent->SendMessage(Protocol::Rooms(this->lobby_.ListRooms()));
            }

            int roomId = room->GetId();
            this->lobby_.DestroyRoom(roomId);
        }

        client.SendMessage(Protocol::Rooms(this->lobby_.ListRooms()));
        return ClientState::LOBBY;
    };

    // Register ping and pong handlers

    Handler PingHandler = [](ClientHandler& client, const Message& message) {
        Logger::Instance().Info("PING by [" + client.GetNick() + "]");
        client.SendMessage(Protocol::Pong());

        return client.GetState();
    };
    
    Handler PongHandler = [](ClientHandler& client, const Message& message) {
        Logger::Instance().Info("PONG by [" + client.GetNick() + "]");
        return client.GetState();
    };

    RegisterInAllStates(MessageType::PING, PingHandler);
    RegisterInAllStates(MessageType::PONG, PongHandler);
}

/* Handles the message based on the client state. */
void MessageProcessor::HandleMessage(ClientHandler& client, const Message& message) const {
    auto foundHandler = table_.find({client.GetState(), message.type});

    if (foundHandler == table_.end()) {
        Logger::Instance().Warn("Rejected message for [" + client.GetNick() + "] in state=" +
                                std::to_string(static_cast<int>(client.GetState())));
        throw ProtocolError(ErrorCode::WRONG_STATE, "Message not allowed in this state");
    }

    ClientState oldState = client.GetState();
    ClientState newState = foundHandler->second(client, message);
    client.SetState(newState);
    Logger::Instance().Info("STATE [" + client.GetNick() + "]: " +
                            std::to_string(static_cast<int>(oldState)) + " -> " +
                            std::to_string(static_cast<int>(newState)));
}

/* Adds a handler to the table for all states. */
void MessageProcessor::RegisterInAllStates(MessageType type, Handler handler) {
    for (ClientState state : allStates_) {
        table_[{state, type}] = handler;
    }
}