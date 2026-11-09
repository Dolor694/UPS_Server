#pragma once

#include <map>
#include <vector>
#include <memory>
#include <functional>
#include <shared_mutex>

#include "ClientHandler.h"
#include "Room.h"
#include "ProtocolError.h"

struct RoomInfo {
    int id;
    std::string owner;
    int playerCount;
};

class Lobby {
private:
    size_t maxRooms_;
    int nextId_ = 1;
    std::map<int, std::shared_ptr<Room>> rooms_;
    mutable std::shared_mutex mutex_;

public:
    /**
     * @brief Constructs the lobby class.
     * @param maxRooms The maximum allowed number of rooms.
     */
    explicit Lobby(size_t maxRooms);

    /**
     * @brief Gets all rooms in the lobby.
     * @return The list of the rooms.
     */
    std::vector<RoomInfo> ListRooms() const;

    /**
     * @brief Creates a new room.
     * @param client The client creating the room.
     * @return The room created.
     */
    std::shared_ptr<Room> CreateRoom(const std::shared_ptr<ClientHandler>& client);

    /**
     * @brief Joins client to the room.
     * @param roomId The id of the room.
     * @param client The client attempting to join.
     * @return True if the join was succesfull, False otherwise.
     */
    void JoinRoom(int roomId, const std::shared_ptr<ClientHandler>& client);

    /**
     * @brief Destroy a room with a certain id.
     * @param position The room id.
     */
    void DestroyRoom(int roomId);
};