#pragma once

#include <vector>
#include <memory>
#include <utility>
#include <map>
#include <algorithm>
#include <unordered_set>

#include "Matrix.h"
#include "Tile.h"
#include "Ship.h"
#include "Coord2D.h"

/* Enum representing a possible outcome of a shot. */
enum class PossibleShotResult {
    MISS,           // A water tile was shot
    HIT,            // A ship was hit
    MINE_HIT,       // A Mine was hit
    REVEALED_SHIP,  // A ship was revelaed by the radar
    REVEALED_MINE,  // A mine was revealed by the radar
    REVEALED_EMPTY // An empty tile was revealed by the radar
};

/* Enum representing a type of shot used. */
enum class ShotType {
    SINGLE,         // 1x1
    AREA_3X3,       // 3x3
    LINE_HORIZ,     // horizontal line
    LINE_VERT,      // vertical line
    RADAR_3X3       // Radar
};

enum class ShipPlacementOutcome {
    OUT_OF_BOUNDS,
    SHIP_OVER_SHIP,
    MINE_OVER_SHIP,
    WRONG_AMOUNT_OF_SHIPS,
    WRONG_SHIP_LENGTHS,
    SUCCESS
};

enum class ShotOutcome {
    OUT_OF_BOUNDS,
    WHOLE_FOOTPRINT_SHOT,
    SUCCESS,
    ON_COOLDOWN
};

/* A structure representing result of a shot. */
struct ShotReport {
    ShotOutcome outcome;                                            // The outcome of the shot.
    std::vector<std::pair<Coord2D, PossibleShotResult>> tiles;      // The result of the action.
    std::vector<std::shared_ptr<Ship>> sunkShips;                   // The vector of sunk ships by the shot.
};

class GameBoard {
private:
    size_t shipsAfloat_;
    size_t shipCount_;
    std::unordered_set<std::shared_ptr<Ship>> sunkShips_;
    Matrix<Tile> grid_;


public:
    /**
     * @brief Constructs the GameBoard.
     * @param rows The amount of rows of the board (deflaut = 10).
     * @param cols The amount of columns of the board (deflaut = 10).
     * @param shipCount The amount of ships placed in the beginning of the game.
     */
    GameBoard(size_t rows = 10, size_t cols = 10, size_t shipCount);

    /**
     * @brief Gets the set of sunk ships.
     * @return The set of sunk ships.
     */
    const std::unordered_set<std::shared_ptr<Ship>>& GetSunkShips() const;

    /**
     * @brief Gets the game field.
     * @return The game field.
     */
    const Matrix<Tile>& GetGrid() const;

    /**
     * @brief Places the fleet on the board.
     * @param ships All of the ships to be placed on the board.
     * @param mine The position of the mine to be placed on the board.
     * @param countOfSizes The allowed counts of each ship size.
     * @return The outcome of the ship placement.
     */
    ShipPlacementOutcome PlaceFleet(const std::vector<std::shared_ptr<Ship>>& ships, const Coord2D& mine,
                                    const std::map<size_t, size_t>& countOfSizes);

    /**
     * @brief Executes a shot or a special shot on a selected position.
     * @param shot The coordinates of the shot.
     * @param type The type of the shot.
     * @return The outcome of the shot.
     */
    ShotReport Shoot(const Coord2D& shot, const ShotType& type);

    /**
     * @brief Checks if all ships were sunk.
     * @return True if all ships were sunk, False otherwise.
     */
    bool AreAllShipsSunk() const;


private:
    /**
     * @brief Checks if given coordinates are in bounds.
     * @param coords The coordinates to check.
     * @return True if valid, else False. 
     */
    bool ValidateCoordinates(const Coord2D& coords) const;

    /**
     * @brief Simulates a placement of the whole fleet.
     * @param shipsToPlace A vector of ships to be placed on the board.
     * @param minePLacement Coordinates for the mine to be placed.
     * @param countOfSizes A map containing counts of each ship length.
     * @return An enum value of the fleet placement outcome.
     */
    ShipPlacementOutcome SimulateFleetPlacement(const std::vector<std::shared_ptr<Ship>>& shipsToPlace, const Coord2D& minePlacement,
                                                const std::map<size_t, size_t>& countOfSizes) const;

    /**
     * @brief Simulates a placement of one ship.
     * @param simulatedBoard A matrix, which will represent the gaming board.
     * @param shipToPlace A ship to be placed on the board.
     * @return An enum value of the fleet placement outcome.
     */
    ShipPlacementOutcome SimulateShipPlacement(Matrix<char>& simulatedBoard, const std::shared_ptr<Ship> shipToPlace) const;

    /**
     * @brief Places a ship on the board.
     * @param ship The ship to be placed.
     */
    void PlaceShip(const std::shared_ptr<Ship> ship);

    /**
     * @brief Checks if the ship amounts based on their sizes are correct.
     * @param ships The ships to be placed.
     * @param countOfSizes A map of allowed ship counts based on their sizes.
     * @return True if the count is correct, False otherwise. 
     */
    bool CheckShipSizeCounts(const std::vector<std::shared_ptr<Ship>>& ships, std::map<size_t, size_t> countOfSizes) const;

    /**
     * @brief Calculates all coordinates, which will be affected by the shot.
     * @param shot The aimed at location of the shot.
     * @param type The type of the shot.
     * @return A vector of coordinates the shot will affect.
     */ 
    std::vector<Coord2D> CalculateShotFootprint(const Coord2D& shot, const ShotType& type) const;

    /**
     * @brief Simulates a shot or a barrage.
     * @param shots The vector of all the shots in a barrage.
     * @return The outcome of the shot.
     */
    ShotOutcome ValidateShot(std::vector<Coord2D>& shots);

    /**
     * @brief Gets the result of the that was shot at.
     * @param coord The coordinates of the shot tile.
     * @return A pair <coordinate of the shot, shot result>.
     */
    std::pair<Coord2D, PossibleShotResult> GetShotTileResult(const Coord2D& coord) const;

    /**
     * @brief Gets the result of the that was scanned.
     * @param coord The coordinates of the scanned tile.
     * @return A pair <coordinate of the shot, scan result>.
     */
    std::pair<Coord2D, PossibleShotResult> GetScanTileResult(const Coord2D& coord) const;

    /**
     * @brief Hits the ship on a tile.
     * @param tile The tile to hit.
     * @return The pointer to the ship if it was destroyed, nullptr otherwise. 
     */
    std::shared_ptr<Ship> HitShipOnTile(const Tile& tile);
};