#include "GameContext.h"

//*** The Cooldown class ***//

/* Constructs the cooldown class; */
Cooldown::Cooldown(const int maxCooldown) : maxCooldown_(maxCooldown), cooldownMap_() {
    cooldownMap_[ShotType::AREA_3X3] = 0;
    cooldownMap_[ShotType::RADAR_3X3] = 0;
    cooldownMap_[ShotType::LINE_HORIZ] = 0;
    cooldownMap_[ShotType::LINE_VERT] = 0;
}

/* Gets the cooldown map. */
const std::map<ShotType, int>& Cooldown::GetCooldownMap() const noexcept {
    return cooldownMap_;
}

/* Checks if a shot is available to be used. */
bool Cooldown::IsShotAvailable(const ShotType& type) const {
    // single shot is always available
    if (type == ShotType::SINGLE) {
        return true;
    }

    return (cooldownMap_.at(type) <= 0);
}

/* Sets all the cooldowns to its maximum. */
void Cooldown::SetToMaxCooldown() {
    for (auto& cooldown : cooldownMap_) {
        cooldown.second = maxCooldown_;
    }
}

/* Decreases all cooldowns by one. */
void Cooldown::DecreaseCooldowns() {
    for (auto& cooldown : cooldownMap_) {
        cooldown.second = std::max(cooldown.second - 1, 0);
    }
}

/* Sets a special type of shot to max. */
void Cooldown::UseShot(const ShotType& shotType) {
    if (shotType == ShotType::SINGLE) {
        return;
    }

    cooldownMap_[shotType] = maxCooldown_;
}



//*** The GameContext class ***//

/* Constructs the GameContext with custom settings. */
GameContext::GameContext(const GameSettings& settings, const std::string& player1Name, const std::string& player2Name) :
settings_(settings), playerContexts_(), turn_(0) {
    playerContexts_[0].playerName = player1Name;
    playerContexts_[1].playerName = player2Name;

    for (auto& oneContext : playerContexts_) {
        oneContext.board = std::make_unique<GameBoard>(settings.boardSize, settings.boardSize, settings.shipCount);
        oneContext.cooldowns = std::make_unique<Cooldown>(settings.maxCooldown);
    }
}

/* Constructs the GameContext with default settings. */
GameContext::GameContext(const std::string& player1Name, const std::string& player2Name) :
settings_(), playerContexts_(), turn_(0) {
    playerContexts_[0].playerName = player1Name;
    playerContexts_[1].playerName = player2Name;

    for (auto& oneContext : playerContexts_) {
        oneContext.board = std::make_unique<GameBoard>(settings_.boardSize, settings_.boardSize, settings_.shipCount);
        oneContext.cooldowns = std::make_unique<Cooldown>(settings_.maxCooldown);
    }
}

/* Gets the player contexts. */
const std::array<SingleGameContext, 2>& GameContext::GetPlayerContexts() const {
    return playerContexts_;
}

/* Gets the players cooldowns. */
const Cooldown& GameContext::GetCooldowns(int player) const {
    return *(playerContexts_[player].cooldowns);
}

/* Gets the demo value. */
bool GameContext::GetDemo() const {
    return settings_.demo;
}

/* Gets the players turn. */
int GameContext::GetTurn() const {
    return turn_;
}

/* Gets the settings of the game. */
const GameSettings& GameContext::GetSettings() const {
    return settings_;
}

/* Sets the demo setting. */
void GameContext::SetDemo(const bool demo) {
    settings_.demo = demo;
}

/* Places a fleet of a player. */
ShipPlacementOutcome GameContext::PlaceFleet(const int playerNum, const std::vector<std::shared_ptr<Ship>>& ships,
                                             const Coord2D& mine) {
    return playerContexts_[playerNum].board->PlaceFleet(ships, mine, settings_.countsOfSizes);
}

/* Shoots on a board of the waiting player */
ShotReport GameContext::Shoot(const Coord2D& shot, const ShotType& type) {
    int shootingPlayer = turn_;
    int shotPlayer = turn_ ^ 1;

    ShotReport report;

    // If the shot is not available return information about its cooldown.
    if (!playerContexts_[shootingPlayer].cooldowns->IsShotAvailable(type)) {
        report.outcome = ShotOutcome::ON_COOLDOWN;
        return report;
    }

    report = playerContexts_[shotPlayer].board->Shoot(shot, type);

    // Set cooldown of the shooting player to max if a special shot was used and the shot was executed
    if (type != ShotType::SINGLE && report.outcome == ShotOutcome::SHOT_SUCCESS) {
        playerContexts_[shootingPlayer].cooldowns->UseShot(type);
    }

    // Check if a mine was hit and set the cooldowns on the shooting player to maximum if it was
    for (auto& tile : report.tiles) {
        if (tile.second == PossibleShotResult::MINE_HIT) {
            SetPlayersCooldownsToMax(shootingPlayer);
        }
    }

    return report;
}

/* Gets the name of the player whose turn it is. */
std::string GameContext::GetPlayerOnTurnName() const {
    return playerContexts_[turn_].playerName;
}

/* Check if the game is over. */
bool GameContext::IsOver() const {
    for (auto& context : playerContexts_) {
        if (context.board->AreAllShipsSunk()) {
            return true;
        }
    }

    return false;
}

/* Swaps turn and decreases players cooldowns. */
void GameContext::EndTurn() {
    SwapTurn();
    playerContexts_[turn_].cooldowns->DecreaseCooldowns();
}

// PRIVATE FUNCTIONS

/* Sets cooldowns of a player to maximum. */
void GameContext::SetPlayersCooldownsToMax(const int playerNum) {
    playerContexts_[playerNum].cooldowns->SetToMaxCooldown();
}

/* Swaps the turn of the players. */
void GameContext::SwapTurn() {
    turn_ ^= 1;
}