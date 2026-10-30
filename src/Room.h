#pragma once

#include <string>
#include <memory>
#include <array>

#include "GameContext.h"

class ClientHandler;

enum class RoomPhase {
    WAITING_FOR_PLAYER,
    SETUP,
    PLACEMENT,
    PLAYING,
    FINISHED
};



class Room {
public:
    explicit Room(int id);

    int Id() const;
    bool IsFull() const;
    int PlayerCount() const;
    RoomPhase Phase() const;

    bool AddPlayer(ClientHandler* player);        // false = místnost je plná
    void RemovePlayer(ClientHandler* player);
    ClientHandler* Opponent(const ClientHandler& player) const;

    void OnGamemode(ClientHandler& from, const GamemodeMessage& m);
    void OnShips(ClientHandler& from, const ShipsMessage& m);
    void OnShoot(ClientHandler& from, const ShootMessage& m);

private:
    int id_;
    RoomPhase phase_ = RoomPhase::WAITING_FOR_PLAYER;
    std::array<ClientHandler*, 2> players_{nullptr, nullptr};
    std::array<bool, 2> shipsPlaced_{false, false};
    GameSettings settings_;
    std::unique_ptr<GameContext> game_; 
};