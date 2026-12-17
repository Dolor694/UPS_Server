#include "Lobby.h"

/* Constructs the lobby class. */
Lobby::Lobby(size_t maxRooms) : maxRooms_(maxRooms) {}

/* Lists all rooms in the lobby. */
std::vector<RoomInfo> Lobby::ListRooms() const {
    std::vector<RoomInfo> roomsInformation;

    // Get the information from every room 
    for (const auto& [id, room] : rooms_) {
        roomsInformation.push_back({id, room->GetOwnerNick(), room->GetPlayerCount()});
    }

    return roomsInformation;
}

/* Gets all rooms. */
std::vector<std::shared_ptr<Room>> Lobby::GetRooms() const {
    std::vector<std::shared_ptr<Room>> allRooms;
    allRooms.reserve(rooms_.size());

    for (const auto& [id, room] : rooms_) {
        allRooms.push_back(room);
    }

    return allRooms;
}

/* Finds a room in the lobby by a token. */
std::shared_ptr<Room> Lobby::FindRoomByToken(const std::string& token) {
    for (const auto& [id, room] : rooms_) {
        // Check if the token matches any players token
        if (room->GetPhase() == RoomState::WAITING_FOR_DISCONNECTED && room->HasToken(token)) {
            return room;
        }
    }
    
    return nullptr;
}

/* Creates a new room. */
std::shared_ptr<Room> Lobby::CreateRoom(const std::shared_ptr<ClientHandler>& client) {
    Logger::Instance().Debug("Lobby::CreateRoom start, rooms=" + std::to_string(rooms_.size()));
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
    
    Logger::Instance().Debug("Lobby::CreateRoom done, id=" + std::to_string(id) + ", index=" + std::to_string(index));

    return room;
}

/* Joins client to the room. */
void Lobby::JoinRoom(int roomId, const std::shared_ptr<ClientHandler>& client) {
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

/* Destroy a room with a certain id. */
void Lobby::DestroyRoom(int roomId) {
    rooms_.erase(roomId);
}