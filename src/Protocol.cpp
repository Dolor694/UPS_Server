#include "Protocol.h"

#include <unordered_map>
#include <map>
#include <format>
#include <utility>

#include "Tile.h"

// Basic comunication

std::string Protocol::Welcome(const std::string& token) {
    return std::format("WELCOME|{}", token);
}

std::string Protocol::Ok() {
    return "OK";
}

std::string Protocol::Ping() {
    return "PING";
}

std::string Protocol::Pong() {
    return "PONG";
}

std::string Protocol::Error(ErrorCode code, const std::string& detail) {
    return "ERROR|" + std::string(ToString(code)) + "|" + detail;
}

std::string Protocol::Rooms(const std::vector<RoomInfo>& rooms) {
    if (rooms.empty()) {
        return "ROOMS";
    }

    std::string message = "ROOMS|";

    for (size_t i = 0; i < rooms.size(); ++i) {
        // Split the room data by ;
        if (i > 0) {
            message += ';';
        }

        message += std::to_string(rooms[i].id) + ',' + rooms[i].owner + ',' + std::to_string(rooms[i].players);
    }

    return message;
}

std::string Protocol::Lobby(bool waiting) {
    if (waiting) {
        return "LOBBY|WAITING";
    }

    return "LOBBY|READY";
}

// Game preparation

std::string Protocol::OpponentJoined(const std::string& nick) {
    return std::format("OPPONENT|JOINED;{}", nick);
}

std::string Protocol::OpponentOffline() {
    return "OPPONENT|OFFLINE";
}

std::string Protocol::OpponentOnline() {
    return "OPPONENT|ONLINE";
}

std::string Protocol::Ready() {
    return "READY";
}

std::string Protocol::Start(bool youStart) {
    if (youStart) {
        return "START|1";
    }

    return "START|0";
}

std::string Protocol::DemoShips(std::shared_ptr<Room> room,
                                std::shared_ptr<ClientHandler> opponent) {
    if (!room || !opponent) {
        return "DEMOSHIPS|";
    }

    const auto& gamePtr = room->GetGameContext();
    if (!gamePtr) {
        return "DEMOSHIPS|";
    }

    const int opponentIndex = room->GetPlayerIndex(*opponent);

    if (opponentIndex < 0 || opponentIndex > 1) {
        return "DEMOSHIPS|";
    }

    const auto& contexts = gamePtr->GetPlayerContexts();
    const GameBoard* board = contexts[static_cast<size_t>(opponentIndex)].board.get();
    if (!board) {
        return "DEMOSHIPS|";
    }

    return "DEMOSHIPS|" + Protocol::ToString(*board, false);
}

// Game

std::string Protocol::Turn(bool yourTurn) {
    if (yourTurn) {
        return "TURN|YOUR_TURN";
    }

    return "TURN|WAIT";
}

std::string Protocol::Update(const ShotReport& report, bool ownBoard) {
    std::string message = "UPDATE|";
    message += ownBoard ? "1|" : "0|"; 

    // Send the hit tiles
    bool first = true;
    for (const auto& [coord, result] : report.tiles) {
        if (!first) {
            message += ';';
        }

        message += ToString(result);
        message += ',';
        message += ToString(coord);
        first = false;
    }

    // Send the ships sunk by the shot
    if (!report.sunkShips.empty()) {
        message += "|SHIPSSUNK;";
        first = true;

        for (const auto& ship : report.sunkShips) {

            std::vector<Coord2D> coords = ship->GetCoords();
            if (!first) {
                message += ';';
            }

            message += ToString(coords.front()) + "," + ToString(coords.back());
            first = false;
        }
    }

    return message;
}

std::string Protocol::Cooldowns(const Cooldown& cooldowns) {
    std::string message = "COOLDOWNS|";

    const std::map<ShotType, int>& cooldownMap = cooldowns.GetCooldownMap();

    bool first = true;
    for (auto& cooldown : cooldownMap) {
        if (!first) {
            message += ';';
        }

        message += ToString(cooldown.first) + "," + std::to_string(cooldown.second);
        first = false;
    }

    return message;
}

std::string Protocol::Over(bool youWin) {
    if (youWin) {
        return "OVER|WIN";
    }

    return "OVER|LOSE";
}

// Disconnection

std::string Protocol::DisconnectTimeout(size_t timeoutSeconds){
    return std::format("DISCONNECT|TIMEOUT,{}", timeoutSeconds);
}

std::string Protocol::DisconnectLeft() {
    return "DISCONNECT|LEFT";
}


std::string Protocol::Recover(const GameContext& game, int playerIndex) {
    const std::array<SingleGameContext, 2>& contexts = game.GetPlayerContexts();

    // Mask the enemy board if the game is not in the demo mode
    bool mask = !game.GetSettings().demo;

    int enemyIndex = playerIndex == 0 ? 1 : 0;

    std::string myBoard = ToString(*contexts[playerIndex].board, false);
    std::string enemyBoard = ToString(*contexts[enemyIndex].board, mask);

    std::string myCooldowns = Cooldowns(*contexts[playerIndex].cooldowns);
    std::string enemyCooldowns = Cooldowns(*contexts[enemyIndex].cooldowns);

    bool myTurn = game.GetTurn() == playerIndex ? true : false;

    std::string turn = Turn(myTurn);

    return std::format("RECOVER|{}:{};{}:{};{}", myBoard, enemyBoard, myCooldowns, enemyCooldowns, turn);
}

// Helpers

std::string Protocol::ToString(const Coord2D& coord) {
    return std::string(1, static_cast<char>('A' + coord.mRow)) + std::to_string(coord.mCol + 1);
}

std::string Protocol::ToString(ErrorCode code) {
    static const std::unordered_map<ErrorCode, std::string> codeMap = {
        { ErrorCode::BAD_FORMAT, "BAD_FORMAT" },
        { ErrorCode::BAD_VALUE, "BAD_VALUE" },
        { ErrorCode::UNKNOWN_TYPE, "UNKNOWN_TYPE" },
        { ErrorCode::WRONG_STATE, "WRONG_STATE" }
    };

    auto message = codeMap.find(code);

    if (message == codeMap.end()) {
        return "Unknown error";
    }

    return message->second;
}

std::string Protocol::ToString(ShipPlacementOutcome outcome) {
    static const std::unordered_map<ShipPlacementOutcome, std::string> placementMap = {
        { ShipPlacementOutcome::SUCCESS, "Success" },
        { ShipPlacementOutcome::OUT_OF_BOUNDS, "A ship or a mine was placed out of bounds" },
        { ShipPlacementOutcome::SHIP_OVER_SHIP, "Two ships were place over each other" },
        { ShipPlacementOutcome::MINE_OVER_SHIP, "A mine was placed over your ship" },
        { ShipPlacementOutcome::WRONG_AMOUNT_OF_SHIPS, "Too manz ships placed" },
        { ShipPlacementOutcome::WRONG_SHIP_LENGTHS, "The sizes or count of the ships does not match the game settings" }
    };

    auto message = placementMap.find(outcome);

    if (message == placementMap.end()) {
        return "Unknown error while placing fleet";
    }

    return message->second;
}

std::string Protocol::ToString(ShotOutcome outcome) {
    static const std::unordered_map<ShotOutcome, std::string> shotMap = {
        { ShotOutcome::SHOT_SUCCESS, "Success" },
        { ShotOutcome::SHOT_OUT_OF_BOUNDS, "The shot was aimed out of bounds" },
        { ShotOutcome::WHOLE_FOOTPRINT_SHOT, "All tiles affected by the shot were already shot" },
        { ShotOutcome::ON_COOLDOWN, "The shot type used is on cooldown" }
    };

    auto message = shotMap.find(outcome);

    if (message == shotMap.end()) {
        return "Unknown outcome of the shot";
    }

    return message->second;
}

std::string Protocol::ToString(PossibleShotResult result) {
    static const std::unordered_map<PossibleShotResult, std::string> shotResultMap = {
        { PossibleShotResult::MISS, "MISS" },
        { PossibleShotResult::HIT, "HIT" },
        { PossibleShotResult::MINE_HIT, "MINE_HIT" },
        { PossibleShotResult::REVEALED_SHIP, "REVEALED_SHIP" },
        { PossibleShotResult::REVEALED_MINE, "REVEALED_MINE" },
        { PossibleShotResult::REVEALED_EMPTY, "REVEALED_EMPTY" }
    };

    auto message = shotResultMap.find(result);

    if (message == shotResultMap.end()) {
        return "Unknown result of the shot";
    }

    return message->second;
}

std::string Protocol::ToString(ShotType type) {
    static const std::unordered_map<ShotType, std::string> shotTypeMap = {
        { ShotType::SINGLE, "STD" },
        { ShotType::AREA_3X3, "AREA" },
        { ShotType::LINE_HORIZ, "HORIZ" },
        { ShotType::LINE_VERT, "VERT" },
        { ShotType::RADAR_3X3, "RADAR" }
    };

    auto message = shotTypeMap.find(type);

    if (message == shotTypeMap.end()) {
        return "Unknown shot type";
    }

    return message->second;
}

std::string Protocol::ToString(const GameBoard& board, bool mask) {
    // The map of tile combinations to their string representation
    static const std::map<std::pair<TileState, TileType>, char> tileMap = {
        { {TileState::UNKNOWN, TileType::EMPTY}, '1' },
        { {TileState::UNKNOWN, TileType::SHIP}, '2' },
        { {TileState::UNKNOWN, TileType::MINE}, '3' },
        { {TileState::REVEALED, TileType::EMPTY}, '4' },
        { {TileState::REVEALED, TileType::SHIP}, '5' },
        { {TileState::REVEALED, TileType::MINE}, '6' },
        { {TileState::SHOT, TileType::EMPTY}, '7' },
        { {TileState::SHOT, TileType::SHIP}, '8' },
        { {TileState::SHOT, TileType::MINE}, '9' },
    };

    std::string boardOut;

    // If the mask is on, replace all unknown states with '0'
    const Matrix<Tile>& grid = board.GetGrid();

    // Extract the grid data
    bool first = true;
    for (size_t i = 0; i < grid.GetRows(); ++i) {
        for (size_t j = 0; j < grid.GetCols(); ++j) {
            const Tile& tile = grid(i, j);
            if (!first) {
                boardOut += ',';
            }

            if (mask && tile.state == TileState::UNKNOWN) {
                boardOut += '0';
            }
            else {
                auto tileCode = tileMap.find({tile.state, tile.type});

                boardOut += tileCode->second;
            }

            first = false;
        }
    }

    return boardOut;
}