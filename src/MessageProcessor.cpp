#include "MessageProcessor.h"

#include "Protocol.h"

#include <variant>
#include <stdexcept>

MessageProcessor::MessageProcessor(Lobby& lobby) : lobby_(lobby) {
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

    // Register the handlers for incoming messages

    table_[{ClientState::AWAIT_HELLO, MessageType::HELLO}] = [](ClientHandler& client, const Message& message) {
        client.SendMessage(Protocol::Welcome(client.GetToken()));
        return ClientState::AWAIT_NICK;
    };

    table_[{ClientState::AWAIT_HELLO, MessageType::RECONNECT}] = [this](ClientHandler& client, const Message& message) {
        std::string token = std::get<ReconnectMessage>(message.data).token;
        
        // Find the room by the token
        std::shared_ptr<Room> room = this->lobby_.FindRoomByToken(token);
        if (!room) {
            throw ProtocolError(ErrorCode::BAD_VALUE, "Invalid or expired reconnect token");
        }

        // Handle the reconnect (pass shared_ptr of the client)
        room->HandleReconnect(client.shared_from_this(), token);

        // return to the playing state
        return ClientState::PLAYING;
    };

    table_[{ClientState::AWAIT_NICK, MessageType::NICK}] = [this](ClientHandler& client, const Message& message) {
        // Set the nick
        std::string nick = std::get<NickMessage>(message.data).nick;
        client.SetNick(nick);
        // Send the messages to the cilent and put him to the lobby
        client.SendMessage(Protocol::Ok());
        client.SendMessage(Protocol::Rooms(this->lobby_.ListRooms()));
        return ClientState::LOBBY;
    };

    table_[{ClientState::LOBBY, MessageType::ROOMLIST}] = [this](ClientHandler& client, const Message& message) {
        std::vector<RoomInfo> rooms = this->lobby_.ListRooms();
        client.SendMessage(Protocol::Rooms(rooms));
        return ClientState::LOBBY;
    };

    table_[{ClientState::LOBBY, MessageType::CREATE}] = [this](ClientHandler& client, const Message& message) {
        std::shared_ptr<ClientHandler> cli = std::make_shared<ClientHandler>(client);

        this->lobby_.CreateRoom(cli);
        
        client.SendMessage(Protocol::Ok());
        return ClientState::GAME_SETUP;
    };

    table_[{ClientState::LOBBY, MessageType::JOIN}] = [this](ClientHandler& client, const Message& message) {
        std::shared_ptr<ClientHandler> cli = std::make_shared<ClientHandler>(client);

        int roomId = std::get<JoinMessage>(message.data).roomNumber;

        this->lobby_.JoinRoom(roomId, cli);

        client.SendMessage(Protocol::Ok());

        // Send the information about the player to the player in lobby.
        std::shared_ptr<Room> room = client.GetRoom();
        std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);

        opponent->SendMessage(Protocol::OpponentJoined(client.GetNick()));

        return ClientState::WAITING_FOR_SETUP;
    };

    table_[{ClientState::GAME_SETUP, MessageType::GAMEMODE}] = [](ClientHandler& client, const Message& message) {
        GamemodeMessage gamemode = std::get<GamemodeMessage>(message.data);

        std::shared_ptr<Room> room = client.GetRoom();
        room->SetGamemode(client, gamemode);

        std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);

        client.SendMessage(Protocol::Lobby(false));
        opponent->SendMessage(Protocol::Lobby(false));

        opponent->SetState(ClientState::SHIP_PLACEMENT);
        return ClientState::SHIP_PLACEMENT;
    };

    table_[{ClientState::SHIP_PLACEMENT, MessageType::SHIPS}] = [](ClientHandler& client, const Message& message) {
        ShipsMessage ships = std::get<ShipsMessage>(message.data);

        std::shared_ptr<Room> room = client.GetRoom();
        room->SetShips(client, ships);

        if (room->AreAllShipsSet()) {
            std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);
            std::shared_ptr<ClientHandler> cli = std::make_shared<ClientHandler>(client);

            // Checks if the starting player is the client sending the message
            bool startingCli = room->GetStartingPlayer() == cli;

            // Send the start messages to the players
            client.SendMessage(Protocol::Start(startingCli));
            opponent->SendMessage(Protocol::Start(!startingCli));

            // Set the opponents state
            opponent->SetState(ClientState::PLAYING);
            
            return ClientState::PLAYING;
        }

        client.SendMessage(Protocol::Ok());
        return ClientState::SHIP_PLACEMENT;
    };

    table_[{ClientState::PLAYING, MessageType::SHOOT}] = [this](ClientHandler& client, const Message& message) {
        ShootMessage shootMessage = std::get<ShootMessage>(message.data);
        std::shared_ptr<Room> room = client.GetRoom();
        if (!room) {
            throw ProtocolError(ErrorCode::WRONG_STATE, "Client is not in a room");
        }

        std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);

        // Execute the shot
        ShotReport report = room->Shoot(client, shootMessage);

        // Send the update messages (The shooting user will update the opponents board and the shot his own)
        client.SendMessage(Protocol::Update(report, false));
        if (opponent) {
            opponent->SendMessage(Protocol::Update(report, true));
        }

        // Send the cooldowns
        client.SendMessage(Protocol::Cooldowns(room->GetGameContext()->GetCooldowns(client.GetPlayerIndex())));

        // Check if the game has ended
        if (room->IsGameOver()) {
            client.SendMessage(Protocol::Over(true));
            if (opponent) {
                opponent->SendMessage(Protocol::Over(false));
                opponent->SetState(ClientState::LOBBY);
            }
            // Delete the room
            int idRoom = room->GetId();
            this->lobby_.DestroyRoom(idRoom);

            // Send the new room list
            client.SendMessage(Protocol::Rooms(lobby_.ListRooms()));
            opponent->SendMessage(Protocol::Rooms(lobby_.ListRooms()));
            return ClientState::LOBBY; 
        }

        // Send the info about the end of turn
        room->GetGameContext()->EndTurn();

        client.SendMessage(Protocol::Turn(false));
        if (opponent) {
            opponent->SendMessage(Protocol::Turn(true));
        }

        return ClientState::PLAYING;
    };

    table_[{ClientState::PLAYING, MessageType::QUIT}] = [this](ClientHandler& client, const Message& message) {
        client.SendMessage(Protocol::Ok());

        std::shared_ptr<Room> room = client.GetRoom();
        std::shared_ptr<ClientHandler> opponent = room->GetOpponent(client);

        opponent->SendMessage(Protocol::DisconnectLeft());
        opponent->SendMessage(Protocol::Over(true));
        opponent->SetState(ClientState::LOBBY);

        int roomId = room->GetId();

        this->lobby_.DestroyRoom(roomId);

        opponent->SendMessage(Protocol::Rooms(this->lobby_.ListRooms()));
        client.SendMessage(Protocol::Rooms(this->lobby_.ListRooms()));

        return ClientState::LOBBY;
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