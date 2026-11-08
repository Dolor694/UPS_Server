#pragma once

#include <iostream>
#include <vector>

#include "Coord2D.h"

class Ship {
private:
    size_t size_;
    size_t hits_ = 0;
    bool isSunk_ = false;
    std::vector<Coord2D> coords_;


public:
    /**
     * @brief Construct a new ship with a certain size.
     * @param size The size of the ship.
     * @param rowStart The starting row of the ship.
     * @param colStart The starting column of the ship.
     * @param horizontal A boolean signifying the ships rotation.
     */
    Ship(size_t size, size_t rowStart, size_t colStrat, bool horizontal);

    /**
     * @brief Constructs a new ship from starting and ending coordinates.
     * @param start The starting coordinate of the ship.
     * @param end The ending coordinate of the ship.
     */
    Ship(const Coord2D& start, const Coord2D& end);

    /**
     * @brief Gets the ships size.
     * @return The size of the ships.
     */
    size_t GetSize() const noexcept;

    /**
     * @brief Gets the amount of hits the ship has taken.
     * @return The amount of hits taken.
     */
    size_t GetHits() const noexcept;

    /**
     * @brief Gets the ships coordinates.
     * @return The coordinates of the ship.
     */
    const std::vector<Coord2D>& GetCoords() const noexcept;

    /**
     * @brief Gets the destroyed boolean.
     * @return The bool signifying the ships destruction.
     */
    bool IsDestroyed() const noexcept;

    /**
     * @brief Incements the hit counter and calls Destroy if the ship was destroyed.
     * @param amountOfHits The number of hits the ship will take.
     * @return True is the ship was destroyed False otherwise.
     */
    bool Hit(const size_t amountOfHits);

    /**
     * @brief Sets the isSunk to true to indicate the destruction of the ship.
     */
    void Destroy() noexcept;


private:
    /**
     * @brief Sets all of the coordinates the ship will be occupying.
     * @param rowStart The starting row of the ship.
     * @param colStart The starting column of the ship.
     * @param horizontal An indicator of the ship rotation.
     * @param shipSize The size of the ship.
     * @return A vector of ships coordinates.
     */
    std::vector<Coord2D> CalculateCoordinates(const size_t rowStart, const size_t colStart, const bool horizontal, const size_t shipSize);

    /**
     * @brief Calculates the coordinates in between the starting and ending point.
     * @param start The starting coordinate of the ship.
     * @param end The ending coordinate of the ship.
     * @return A vector of ships coordinates.
     */
    std::vector<Coord2D> CalculateBetweenCoordinates(const Coord2D& start, const Coord2D& end);
};