#include "Lobby.h"

Lobby::Lobby(size_t maxRooms) : maxRooms_(maxRooms) {}

std::vector<RoomInfo> Lobby::ListRooms() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);

    std::vector<RoomInfo> roomsInformation;

    // Get the information from every room 
    for (const auto& [id, room] : rooms_) {
        roomsInformation.push_back({id, room->GetOwnerNick(), room->GetPlayerCount()});
    }

    return roomsInformation;
}

std::shared_ptr<Room> Lobby::CreateRoom(const std::shared_ptr<ClientHandler>& client) {
    std::unique_lock<std::shared_mutex> lock(mutex_);

    if (rooms_.size() >= maxRooms_) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Maximum number of rooms reached");
    }

    // Create the room
    int id = nextId_++;
    std::shared_ptr<Room> room = std::make_shared<Room>(id);
    int index = room->AddPlayer(client);

    // Put the room to the lobby
    rooms_[id] = room;
    client->SetRoom(room, index);
    
    return room;
}

void Lobby::JoinRoom(int roomId, const std::shared_ptr<ClientHandler>& client) {
    std::unique_lock<std::shared_mutex> lock(mutex_);

    auto room = rooms_.find(roomId);

    if (room == rooms_.end()) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Room does not exist");
    }

    std::shared_ptr<Room> targetRoom = room->second;
    

    // Add the client to the room
    int index = targetRoom->AddPlayer(client);

    if (index < 0) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Room is full");
    }

    // Set the clients room
    client->SetRoom(targetRoom, index);
}

void Lobby::DestroyRoom(int roomId) {
    std::unique_lock<std::shared_mutex> lock(mutex_);

    rooms_.erase(roomId);
}