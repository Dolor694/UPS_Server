#pragma once

#include <string>
#include <memory>
#include <array>
#include <optional>
#include <unordered_map>
#include <chrono>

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

class Room : public std::enable_shared_from_this<Room> {
private:
    int id_;
    int readyCount_ = 0;
    int ownerIndex_ = 0;
    int disconnectedPlayerIndex_ = -1;
    RoomState phase_ = RoomState::WAITING_FOR_PLAYER;
    std::array<std::weak_ptr<ClientHandler>, 2> players_;
    std::array<std::string, 2> tokens_;
    std::array<bool, 2> shipsPlaced_{false, false};
    GameSettings settings_;
    std::unique_ptr<GameContext> game_ = nullptr;
    std::chrono::steady_clock::time_point disconnectTime_;
    bool isWaitingForReconnect_ = false;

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
     * @brief Checks if the game is demo.
     * @return True if the game is demo, false otherwise.
     */
    bool IsGameDemo() const;

    /**
     * @brief Gets the phase of the room.
     * @return The room phase.
     */
    RoomState GetPhase() const;

    /**
     * @brief Gets the nick of the owner.
     * @return The nick of the owner.
     */
    std::string GetOwnerNick() const;

    /**
     * @brief Gets the game context of the room.
     * @return The game context.
     */
    const std::unique_ptr<GameContext>& GetGameContext() const;

    /**
     * @brief Gets the opponent.
     * @param player The player whose oponent needs to be gotten.
     * @return The opponent.
     */
    std::shared_ptr<ClientHandler> GetOpponent(const ClientHandler& player) const;

    /**
     * @brief Gets the starting player.
     * @return The starting player.
     */
    std::shared_ptr<ClientHandler> GetStartingPlayer() const;

    /**
     * @brief Gets the index of the player in the room.
     * @param player The player to find.
     * @return Player index or -1 if not found.
     */
    int GetPlayerIndex(const ClientHandler& player) const;

    /**
     * @brief Checks if the room has a token.
     * @param token The token to be looked for.
     * @return True if the token is in the room, False otherwise.
     */
    bool HasToken(const std::string& token) const;

    /**
     * @brief Checks if both players has set their ships.
     * @return True if both players have their ships set, False otherwise.
     */
    bool AreAllShipsSet() const;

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
     * @return The report of the shot.
     */
    ShotReport Shoot(ClientHandler& from, const ShootMessage& message);

    /**
     * @brief Checks if the game is over.
     * @return True if the game is over, False otherwise.
     */
    bool IsGameOver() const;

    // Handlers for the disconnection and reconnection

    /**
     * @brief Checks if the timeout for the disconnection has ran out.
     */
    void CheckDisconnectTimeout();

    /**
     * @brief Handles the disconnect of a player outside an active game.
     * @param player The player who disconnected.
     */
    void HandleDisconnect(const ClientHandler& player);

    /**
     * @brief Handles the disconnect of a player during an active game.
     * @param player The player who disconnected.
     */
    void HandleInGameDisconnect(const ClientHandler& player);

    /**
     * @brief Handles the reconnection of the player.
     * @param player The reconnecting player.
     * @param token The players token.
     */
    void HandleReconnect(std::shared_ptr<ClientHandler> player, const std::string& token);

    /**
     * @brief Resets the room to the initial state.
     */
    void ResetGame();

private: 
    /**
     * @brief Transforms the ship placement outcome to string.
     * @param outcome The outcome of the ship placement.
     * @return The string of the outcome.
     */
    std::string ToString(const ShipPlacementOutcome& outcome);

    /**
     * @brief Transforms the shot outcome to string.
     * @param outcome The outcome of the shot.
     * @return The string of the outcome.
     */
    std::string ToString(const ShotOutcome& outcome);
};