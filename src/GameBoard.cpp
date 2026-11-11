#include "GameBoard.h"

#include <stdexcept>

/* Constructs the GameBoard. */
GameBoard::GameBoard(size_t rows, size_t cols, size_t shipCount) :
        shipsAfloat_(shipCount), shipCount_(shipCount), grid_(Matrix<Tile>(rows, cols)) {}

/* Gets the set of sunk ships. */
const std::unordered_set<std::shared_ptr<Ship>>& GameBoard::GetSunkShips() const {
    return sunkShips_;
}

/* Gets the game field. */
const Matrix<Tile>& GameBoard::GetGrid() const {
    return grid_;
}

/* Places the fleet on the board. */
ShipPlacementOutcome GameBoard::PlaceFleet(const std::vector<std::shared_ptr<Ship>>& ships, const Coord2D& mine, const std::map<size_t, size_t>& countOfSizes) {
    ShipPlacementOutcome outcome = SimulateFleetPlacement(ships, mine, countOfSizes);

    if (outcome != ShipPlacementOutcome::SUCCESS) {
        return outcome;
    }

    for (auto& ship : ships) {
        PlaceShip(ship);
    }

    grid_(mine.mRow, mine.mCol).type = TileType::MINE;

    return ShipPlacementOutcome::SUCCESS;
}

/* Executes a shot or a special shot on a selected position. */
ShotReport GameBoard::Shoot(const Coord2D& shot, const ShotType& type) {
    ShotReport report;

    std::vector<Coord2D> footprint = CalculateShotFootprint(shot, type);

    // If the footprint was empty, the shot was out of bounds
    if (footprint.empty()) {
        report.outcome = ShotOutcome::SHOT_OUT_OF_BOUNDS;
        return report;
    }

    // If the validation refused the shot pass the output outside of the function.
    ShotOutcome validatedOutcome = ValidateShot(footprint);
    if (validatedOutcome != ShotOutcome::SHOT_SUCCESS) {
        report.outcome = validatedOutcome;
        return report;
    }

    // Execute the shot
    if (type != ShotType::RADAR_3X3) {
        for (auto& coord : footprint) {
            Tile& affectedTile = grid_(coord.mRow, coord.mCol);
            affectedTile.state = TileState::SHOT;

            if (affectedTile.type == TileType::SHIP) {
                std::shared_ptr<Ship> destroyed = HitShipOnTile(affectedTile);

                if (destroyed != nullptr) {
                    report.sunkShips.push_back(destroyed);
                }
            }
            // Log the shot outcome on the tile
            report.tiles.emplace_back(GetShotTileResult(coord));
        }
    }
    else {
        for (auto& coord : footprint) {
            if (grid_(coord.mRow, coord.mCol).state == TileState::UNKNOWN) {
                grid_(coord.mRow, coord.mCol).state = TileState::REVEALED;

                // Log the scan outcome on the tile
                report.tiles.emplace_back(GetScanTileResult(coord));
            }
        }
    }

    report.outcome = ShotOutcome::SHOT_SUCCESS;
    return report;
}

/* Checks if all ships were sunk. */
bool GameBoard::AreAllShipsSunk() const {
    return shipsAfloat_ <= 0;
}

// PRIVATE FUNCTIONS

/* Simulates a placement of the whole fleet. */
ShipPlacementOutcome GameBoard::SimulateFleetPlacement(const std::vector<std::shared_ptr<Ship>>& shipsToPlace, const Coord2D& minePlacement,
                                                       const std::map<size_t, size_t>& countOfSizes) const {
    // Make an empty matrix for the simulation
    Matrix<char> simulatedBoard = Matrix(grid_.GetRows(), grid_.GetCols(),'0');

    // check the correct ship count
    if (shipsToPlace.size() != shipCount_) {
        return ShipPlacementOutcome::WRONG_AMOUNT_OF_SHIPS;
    }

    if (!CheckShipSizeCounts(shipsToPlace, countOfSizes)) {
        return ShipPlacementOutcome::WRONG_SHIP_LENGTHS;
    }

    for (auto& ship : shipsToPlace) {
        ShipPlacementOutcome outcome = SimulateShipPlacement(simulatedBoard, ship); 

        // Check if the ship was placed correctly
        if (outcome != ShipPlacementOutcome::SUCCESS) {
            return outcome;
        }
    }

    // Check if the mine is in bounds
    if (!ValidateCoordinates(minePlacement)) {
        return ShipPlacementOutcome::OUT_OF_BOUNDS;
    }

    // simulate the mine placement
    if (simulatedBoard(minePlacement.mRow, minePlacement.mCol) == '1') {
        return ShipPlacementOutcome::MINE_OVER_SHIP;
    }

    return ShipPlacementOutcome::SUCCESS;
}

/* Simulates a placement of one ship. */
ShipPlacementOutcome GameBoard::SimulateShipPlacement(Matrix<char>& simulatedBoard, const std::shared_ptr<Ship> shipToPlace) const {
    std::vector<Coord2D> shipCoords = shipToPlace->GetCoords();

    for (auto& coord : shipCoords) {
        if (!ValidateCoordinates(coord)) {
            return ShipPlacementOutcome::OUT_OF_BOUNDS;
        }

        // Tile already occupied
        if (simulatedBoard(coord.mRow, coord.mCol) == '1') {
            return ShipPlacementOutcome::SHIP_OVER_SHIP;
        }

        // Set the tile to occupied
        simulatedBoard(coord.mRow, coord.mCol) = '1';
    }

    return ShipPlacementOutcome::SUCCESS;
}

/* Checks if given coordinates are in bounds. */
bool GameBoard::ValidateCoordinates(const Coord2D& coords) const {
    if (coords.mRow >= grid_.GetRows()) {
        return false;
    }

    if (coords.mCol >= grid_.GetCols()) {
        return false;
    }

    return true;
}

/* Places a ship on the board. */
void GameBoard::PlaceShip(const std::shared_ptr<Ship> ship) {
    for (auto& coord : ship->GetCoords()) {
        grid_(coord.mRow, coord.mCol).ship = ship;
        grid_(coord.mRow, coord.mCol).type = TileType::SHIP;
    }
}

/* Checks if the ship amounts based on their sizes are correct. */
bool GameBoard::CheckShipSizeCounts(const std::vector<std::shared_ptr<Ship>>& ships, std::map<size_t, size_t> countOfSizes) const {
    for (auto& ship : ships) {
        size_t shipSize = ship->GetSize(); 
        if (countOfSizes.find(shipSize) == countOfSizes.end()) {
            return false;
        }
        else if (countOfSizes[shipSize] == 0){
            return false;
        }
        else {
            countOfSizes[shipSize] -= 1;
        }
    }

    for (auto& count : countOfSizes) {
        if (count.second != 0) {
            return false;
        }
    }

    return true;
}

/* Calculates all coordinates, which will be affected by the shot. */
std::vector<Coord2D> GameBoard::CalculateShotFootprint(const Coord2D& shot, const ShotType& type) const {
    std::vector<Coord2D> footprint;

    // Validate the shot to be in bounds
    if (!ValidateCoordinates(shot)) {
        return footprint;
    }


    if (type == ShotType::SINGLE) {
        footprint.emplace_back(shot);
    }
    else if (type == ShotType::LINE_HORIZ) {
        for (size_t i = 0; i < grid_.GetCols(); ++i) {
            footprint.emplace_back(shot.mRow, i);
        }
    }
    else if (type == ShotType::LINE_VERT) {
        for (size_t i = 0; i < grid_.GetRows(); ++i) {
            footprint.emplace_back(i, shot.mCol);
        }
    }
    else if (type == ShotType::AREA_3X3 || type == ShotType::RADAR_3X3) {
        size_t row_start = (shot.mRow > 0) ? shot.mRow - 1 : 0;
        size_t row_end = std::min(shot.mRow + 1, grid_.GetRows() - 1);

        // Výpočet počátečního a koncového sloupce
        size_t col_start = (shot.mCol > 0) ? shot.mCol - 1 : 0;
        size_t col_end = std::min(shot.mCol + 1, grid_.GetCols() - 1);

        // Naplnění výsledného vektoru souřadnicemi
        for (size_t i = row_start; i <= row_end; ++i) {
            for (size_t j = col_start; j <= col_end; ++j) {
                footprint.emplace_back(i, j);
            }
        }
    }

    return footprint;
}

/* Simulates a shot or a barrage. */
ShotOutcome GameBoard::ValidateShot(std::vector<Coord2D>& shots) {
    for (size_t i = 0; i < shots.size(); ++i) {
        Coord2D& coord = shots[i];

        if (grid_(coord.mRow, coord.mCol).state == TileState::SHOT) {
            shots.erase(shots.begin() + i);
            --i;
        }
    }

    if (!shots.empty()) {
        return ShotOutcome::SHOT_SUCCESS;
    }

    return ShotOutcome::WHOLE_FOOTPRINT_SHOT;
}

/* Gets the result of the that was shot at. */
std::pair<Coord2D, PossibleShotResult> GameBoard::GetShotTileResult(const Coord2D& coord) const {
    const Tile& tile = grid_(coord.mRow, coord.mCol);

    switch (tile.type) {
        case (TileType::EMPTY):
            return std::pair(coord, PossibleShotResult::MISS);
        case (TileType::SHIP):
            return std::pair(coord, PossibleShotResult::HIT);
        case (TileType::MINE):
            return std::pair(coord, PossibleShotResult::MINE_HIT);
    }

    return std::pair(coord, PossibleShotResult::MISS);
}

/* Gets the result of the that was scanned. */
std::pair<Coord2D, PossibleShotResult> GameBoard::GetScanTileResult(const Coord2D& coord) const {
    const Tile& tile = grid_(coord.mRow, coord.mCol);

    switch (tile.type) {
        case (TileType::EMPTY):
            return std::pair(coord, PossibleShotResult::REVEALED_EMPTY);
        case (TileType::SHIP):
            return std::pair(coord, PossibleShotResult::REVEALED_SHIP);
        case (TileType::MINE):
            return std::pair(coord, PossibleShotResult::REVEALED_MINE);
    }

    return std::pair(coord, PossibleShotResult::REVEALED_EMPTY);
}

/* Hits the ship on a tile. */
std::shared_ptr<Ship> GameBoard::HitShipOnTile(const Tile& tile) {
    tile.ship->Hit(1);

    if (tile.ship->IsDestroyed()) {
        sunkShips_.emplace(tile.ship);
        shipsAfloat_--;

        return tile.ship;
    }

    // ship was not destroyed return nullptr
    return nullptr;
}