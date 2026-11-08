#include "Protocol.h"

#include <unordered_map>

// Basic comunication

std::string Protocol::Welcome(const std::string& token) {
    return std::format("WELCOME|{}", token);
}

std::string Protocol::Ok() {
    return "OK";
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


//TODO:
// std::string Protocol::Recover(...) {

// }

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
        { ShotOutcome::SUCCESS, "Success" },
        { ShotOutcome::OUT_OF_BOUNDS, "The shot was aimed out of bounds" },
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