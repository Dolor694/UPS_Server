#pragma once

#include <string>
#include <map>
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <memory>
#include <array>

#include "GameBoard.h"

class Cooldown {
private:
    std::map<ShotType, int> cooldownMap_;
    int maxCooldown_;


public:
    /**
     * @brief Constructs the cooldown class;
     * @param maxCooldown A maximum cooldown each shot can have.
     */
    explicit Cooldown(const int maxCooldown);

    /**
     * @brief Gets the cooldown map.
     * @return The cooldown map.
     */
    const std::map<ShotType, int>& GetCooldownMap() const noexcept;

    /**
     * @brief Checks if a shot is available to be used.
     * @param type The used type of a shot.
     * @return True if the shot is available, False otherwise.
     */
    bool IsShotAvailable(const ShotType& type) const;

    /**
     * @brief Sets all the cooldowns to its maximum.
     */
    void SetToMaxCooldown();

    /**
     * @brief Decreases all cooldowns by one.
     */
    void DecreaseCooldowns();

    /**
     * @brief Sets a special type of shot to max.
     * @param shotType The type of the shot.
     */
    void UseShot(const ShotType& shotType);
};


struct SingleGameContext {
    std::string playerName = "";
    std::unique_ptr<GameBoard> board = nullptr;
    std::unique_ptr<Cooldown> cooldowns = nullptr;
};

struct GameSettings {
    size_t boardSize = 10;
    size_t shipCount = 5;
    std::map<size_t, size_t> countsOfSizes = {{ 5, 1 }, { 4, 1 }, { 3, 2 }, { 2, 1 }};
    int maxCooldown = 5;
    bool demo = false;
};

class GameContext {
private:
    GameSettings settings_;
    std::array<SingleGameContext, 2> playerContexts_;
    int turn_;


public:
    /**
     * @brief Constructs the GameContext with custom settings.
     * @param settings The settings of the game.
     * @param player1Name The name of the first player.
     * @param player2Name The name of the second player.
     */
    GameContext(const GameSettings& settings, const std::string& player1Name, const std::string& player2Name);

    /**
     * @brief Constructs the GameContext with default settings.
     * @param player1Name The name of the first player.
     * @param player2Name The name of the second player.
     */
    GameContext(const std::string& player1Name, const std::string& player2Name);

    /**
     * @brief Gets the player contexts.
     * @return The player contexts.
     */
    const std::array<SingleGameContext, 2>& GetPlayerContexts() const;

    /**
     * @brief Gets the players cooldowns.
     * @param player The player to get cooldowns from.
     * @return The players cooldowns.
     */
    const Cooldown& GetCooldowns(int player) const;

    /**
     * @brief Gets the settings of the game.
     * @return The settings.
     */
    const GameSettings& GetSettings() const;

    /**
     * @brief Gets the demo value.
     * @return The demo value.
     */
    bool GetDemo() const;

    /**
     * @brief Gets the players turn.
     * @return The players turn.
     */
    int GetTurn() const;

    /**
     * @brief Sets the demo setting.
     * @param demo The value of the demo.
     */
    void SetDemo(const bool demo);

    /**
     * @brief Places a fleet of a player.
     * @param playerNum The number of the player. (0, 1)
     * @param ships All ships to be placed on the board.
     * @param mine The coordinates of the mine.
     * @return The outcome of the shot.
     */
    ShipPlacementOutcome PlaceFleet(const int playerNum, const std::vector<std::shared_ptr<Ship>>& ships, const Coord2D& mine);

    /**
     * @brief Shoots on a board of the waiting player
     * @param shot The coordinates of the shot.
     * @param type The type of the shot.
     * @return The report about the shot.
     */
    ShotReport Shoot(const Coord2D& shot, const ShotType& type);

    /**
     * @brief Gets the name of the player whose turn it is.
     * @return The name of the player.
     */
    std::string GetPlayerOnTurnName() const;

    /**
     * @brief Check if the game is over.
     * @return True if the game ended, False otherwise.
     */
    bool IsOver() const;

    /**
     * @brief Swaps turn and decreases players cooldowns. 
     */
    void EndTurn();


private:
    /**
     * @brief Sets cooldowns of a player to maximum.
     * @param playerNum The number of the player. (0, 1)
     */
    void SetPlayersCooldownsToMax(const int playerNum);

    /**
     * @brief Swaps the turn of the players.
     */
    void SwapTurn();
};