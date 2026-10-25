#pragma once

#include <memory>

#include "Ship.h"

/* Enum representing the type of the tile. */
enum class TileType {
    EMPTY,      // An empty tile
    SHIP,       // A tile with the ship
    MINE        // A tile with mine
};

/* Enum representing the state of the tile. */
enum class TileState {
    UNKNOWN,    // Unknown contents of the tile
    REVEALED,   // Revealed by a radar
    SHOT        // A tile that was shot at
};

/* A structure representing the tile. */
struct Tile {
    TileType type = TileType::EMPTY;
    TileState state = TileState::UNKNOWN;
    std::shared_ptr<Ship> ship = nullptr;
};