#pragma once

#include <string>
#include <vector>
#include <optional>

#include "Coord2D.h"
#include "GameBoard.h"
#include "GameContext.h"
#include "ProtocolError.h"
#include "GameBoard.h"
#include "Room.h"

/* Info about one room */
struct RoomInfo {
    int id;
    std::string owner;
    int players; // 1 or 2
};

namespace Protocol {

// Basic comunication

/**
 * @brief Creates a welcome message.
 * @param token The players unique token.
 * @return The welcome message.
 */
std::string Welcome(const std::string& token);

/**
 * @brief Creates the OK message.
 * @return The OK message.
 */
std::string Ok();

/**
 * @brief Creates the PING message.
 * @return The PING message.
 */
std::string Ping();

/**
 * @brief Creates the PONG message.
 * @return The PONG message.
 */
std::string Pong();

/**
 * @brief Creates the error message.
 * @param code The error code.
 * @param detail The description of the error.
 * @return The error message.
 */
std::string Error(ErrorCode code, const std::string& detail);


// Lobby

/**
 * @brief Creates the rooms message.
 * @param rooms The list of available rooms.
 * @return The rooms message.
 */
std::string Rooms(const std::vector<RoomInfo>& rooms);

/**
 * @brief Creates the lobby message.
 * @param waiting Indicates if the player is waiting.
 * @return The lobby message.
 */
std::string Lobby(bool waiting);


// Game preparation

/**
 * @brief Creates the opponent joined message.
 * @param nick The nickname of the opponent.
 * @return The opponent joined message.
 */
std::string OpponentJoined(const std::string& nick);

/**
 * @brief Creates the opponent offline message.
 * @return The opponent offline message.
 */
std::string OpponentOffline();

/**
 * @brief Creates the opponent online message.
 * @return The opponent online message.
 */
std::string OpponentOnline();

/**
 * @brief Creates the ready message.
 * @return The ready message.
 */
std::string Ready();

/**
 * @brief Creates the game start message.
 * @param youStart Indicates if this player starts.
 * @return The game start message.
 */
std::string Start(bool youStart);

/**
 * @brief Creates a demo ships message for a player.
 * @param room The room to get the ships from.
 * @param opponent The player whose ships to send.
 * @return The demo ships message.
 */
std::string DemoShips(std::shared_ptr<Room> room, std::shared_ptr<ClientHandler> opponent);

// Game

/**
 * @brief Creates the turn message.
 * @param yourTurn Indicates if it is this player's turn.
 * @return The turn message.
 */
std::string Turn(bool yourTurn);

/**
 * @brief Creates the update message.
 * @param report The shot report details.
 * @param ownBoard Indicates if it is the own board.
 * @return The update message.
 */
std::string Update(const ShotReport& report, bool ownBoard);

/**
 * @brief Creates the cooldowns message.
 * @param cooldowns The cooldown details.
 * @return The cooldowns message.
 */
std::string Cooldowns(const Cooldown& cooldowns);

/**
 * @brief Creates the game over message.
 * @param youWin Indicates if this player won.
 * @return The game over message.
 */
std::string Over(bool youWin);


// Disconnection

/**
 * @brief Creates the disconnect timeout message.
 * @param timeoutSeconds The timeout duration in seconds.
 * @return The disconnect timeout message.
 */
std::string DisconnectTimeout(size_t timeoutSeconds);

/**
 * @brief Creates the disconnect left message.
 * @return The disconnect left message.
 */
std::string DisconnectLeft();

/**
 * @brief Creates the recovery message.
 * @param game The game context.
 * @param playerIndex The player index in the game.
 * @return The recovery message.
 */
std::string Recover(const GameContext& game, int playerIndex);

// All helpers transform an object to string for sending the message.

/**
 * @brief Transforms coordinates to a string.
 * @param coord The coordinates to transform.
 * @return The string representation of the coordinates.
 */
std::string ToString(const Coord2D& coord);

/**
 * @brief Transforms an error code to a string.
 * @param code The error code to transform.
 * @return The string representation of the error code.
 */
std::string ToString(ErrorCode code);

/**
 * @brief Transforms a ship placement outcome to a string.
 * @param outcome The ship placement outcome to transform.
 * @return The string representation of the outcome.
 */
std::string ToString(ShipPlacementOutcome outcome);

/**
 * @brief Transforms a shot outcome to a string.
 * @param outcome The shot outcome to transform.
 * @return The string representation of the outcome.
 */
std::string ToString(ShotOutcome outcome);

/**
 * @brief Transforms a possible shot result to a string.
 * @param result The possible shot result to transform.
 * @return The string representation of the result.
 */
std::string ToString(PossibleShotResult result);

/**
 * @brief Transforms a shot type to a string.
 * @param type The shot type to transform.
 * @return The string representation of the shot type.
 */
std::string ToString(ShotType type);

/**
 * @brief Transforms a game board to string.
 * @param board The board to be transformed.
 * @param mask The indicator if the board should be masked.
 * @return The string represntation of the board.
 */
std::string ToString(const GameBoard& board, bool mask);
}