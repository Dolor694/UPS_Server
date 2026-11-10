#pragma once

#include <map>
#include <vector>
#include <memory>
#include <functional>
#include <shared_mutex>

#include "ClientHandler.h"
#include "Room.h"
#include "ProtocolError.h"
#include "Protocol.h"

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
     * @brief Gets all rooms.
     * @return All rooms.
     */
    const std::vector<std::shared_ptr<Room>>& GetRooms() const;

    /**
     * @brief Finds a room in the lobby by a token.
     * @param token The token provided by reconnecting player.
     * @return The room found.
     */
    std::shared_ptr<Room> FindRoomByToken(const std::string& token);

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