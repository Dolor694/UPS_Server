#pragma once

#include <string>
#include <memory>
#include <array>
#include <optional>
#include <unordered_map>

#include "GameContext.h"
#include "MessageParser.h"

class ClientHandler;

enum RoomState {
    WAITING_FOR_PLAYER,
    SETUP,
    PLACEMENT,
    PLAYING,
    WAITING_FOR_DISCONNECTED,
    FINISHED,
    EMPTY
};

enum RoomAction {
    PLAYER_JOIN,
    PLAYER_LEFT,
    PLAYER_DISCONNECT,
    PLAYER_RECONECTED,
    SETUP_CONFIRM,
    SHIPS_PLACED_FIRST,
    SHIPS_PLACED_SECOND,
    TIMEOUT,
    GAME_ENDED,
    RETURN_TO_LOBBY
};

class Room {
private:
    int id_;
    RoomState phase_ = RoomState::WAITING_FOR_PLAYER;
    std::array<std::weak_ptr<ClientHandler>, 2> players_;
    std::array<bool, 2> shipsPlaced_{false, false};
    GameSettings settings_;
    std::unique_ptr<GameContext> game_ = nullptr;
    int readyCount_ = 0; 

    static inline const std::unordered_map<RoomState, std::unordered_map<RoomAction, RoomState>> roomStateTable = {
        {RoomState::WAITING_FOR_PLAYER, {
            { RoomAction::PLAYER_JOIN, RoomState::SETUP },
            { RoomAction::PLAYER_LEFT, RoomState::EMPTY }
        }},
        {RoomState::SETUP, {
            { RoomAction::PLAYER_LEFT, RoomState::WAITING_FOR_PLAYER },
            { RoomAction::SETUP_CONFIRM, RoomState::PLACEMENT }
        }},
        {RoomState::PLACEMENT, {
            { RoomAction::PLAYER_LEFT, RoomState::WAITING_FOR_PLAYER },
            { RoomAction::SHIPS_PLACED_FIRST, RoomState::PLACEMENT },
            { RoomAction::SHIPS_PLACED_SECOND, RoomState::PLAYING }
        }},
        {RoomState::PLAYING, {
            { RoomAction::PLAYER_DISCONNECT, RoomState::WAITING_FOR_DISCONNECTED },
            { RoomAction::GAME_ENDED, RoomState::FINISHED }
        }},
        {RoomState::WAITING_FOR_DISCONNECTED, {
            { RoomAction::PLAYER_RECONECTED, RoomState::PLAYING },
            { RoomAction::TIMEOUT, RoomState::FINISHED }
        }},
        {RoomState::FINISHED, {
            { RoomAction::RETURN_TO_LOBBY, RoomState::SETUP }
        }}
    };

public:
    /**
     * @brief Constructs the game room.
     * @param id The room id.
     */
    explicit Room(int id);

    /**
     * @brief Gets the room id.
     * @return The room id.
     */
    int GetId() const;

    /**
     * @brief Gets the player count.
     * @return The player count.
     */
    int GetPlayerCount() const;

    /**
     * @brief Gets the phase of the room.
     * @return The room phase.
     */
    RoomState GetPhase() const;

    /**
     * @brief Gets the opponent.
     * @param player The player whose oponent needs to be gotten.
     * @return The opponent.
     */
    std::shared_ptr<ClientHandler> GetOpponent(const ClientHandler& player) const;

    /**
     * @brief Checks if the room if full.
     * @return True if the room is full, False otherwise.
     */
    bool IsFull() const;

    /**
     * @brief Adds a player to the room.
     * @param player The player to be added to the room.
     * @return The players position in the room -1, if he coud not have been placed.
     */
    int AddPlayer(const std::shared_ptr<ClientHandler>& player);

    /**
     * @brief Removes a player from the room.
     * @param player The player to be removed.
     * @return True if the player was removed succesfully, False otherwise.
     */
    bool RemovePlayer(const std::shared_ptr<ClientHandler>& player);
    
    /**
     * @brief Sets the gamemode of the game. (demo/standard)
     * @param from The player setting the gamemode.
     * @param message The message to set the gamemode.
     */
    void SetGamemode(ClientHandler& from, const GamemodeMessage& message);

    /**
     * @brief Sets the ships of a player.
     * @param from The player setting the ships.
     * @param message The message to set the ships.
     */
    void SetShips(ClientHandler& from, const ShipsMessage& message);

    /**
     * @brief Shoots to the board of the other player.
     * @param from The player shooting.
     * @param message The message of the shot.
     */
    void Shoot(ClientHandler& from, const ShootMessage& message);


private: 
    /**
     * @brief Transforms the ship placement outcome to string.
     * @param outcome The outcome of the ship placement.
     * @return The string of the outcome.
     */
    std::string ToString(const ShipPlacementOutcome& outcome);
};