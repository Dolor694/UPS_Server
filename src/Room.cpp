#include "Room.h"

explicit Room::Room(int id) : id_(id) {}

int Room::GetId() const {
    return id_;
}

int Room::GetPlayerCount() const {
    return playerCount_;
}

RoomPhase Room::GetPhase() const {
    return phase_;
}

std::shared_ptr<ClientHandler> Room::GetOpponent(const ClientHandler& player) const {
    if (playerCount_ != 2) {
        return nullptr;
    }
}