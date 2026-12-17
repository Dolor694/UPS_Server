#include "Ship.h"

#include <stdexcept>

/* Construct a new ship with a certain size. */
Ship::Ship(size_t size, size_t rowStart, size_t colStrat, bool horizontal) 
    : size_(size), coords_(CalculateCoordinates(rowStart, colStrat, horizontal, size)) {};

    /* Constructs a new ship from starting and ending coordinates. */
Ship::Ship(const Coord2D& start, const Coord2D& end) {
    coords_ = CalculateBetweenCoordinates(start, end);

    size_ = coords_.size();
};

/* Gets the ships size. */
size_t Ship::GetSize() const noexcept {
    return size_;
}

/* Gets the amount of hits the ship has taken. */
size_t Ship::GetHits() const noexcept { 
    return hits_;
}
/* Gets the ships coordinates. */
const std::vector<Coord2D>& Ship::GetCoords() const noexcept {
    return coords_;
}

/* Gets the destroyed boolean. */
bool Ship::IsDestroyed() const noexcept {
    return isSunk_;
}

/* Incements the hit counter and calls Destroy if the ship was destroyed. */
bool Ship::Hit(const size_t amountOfHits) {
    hits_ += amountOfHits;

    if (hits_ >= size_) {
        Destroy();
    }

    return isSunk_;
}

/* Sets the isSunk to true to indicate the destruction of the ship. */
void Ship::Destroy() noexcept {
    isSunk_ = true;
}

// PRIVATE FUNCTIONS

/* Sets the isSunk to true to indicate the destruction of the ship. */
std::vector<Coord2D> Ship::CalculateCoordinates(const size_t rowStart, const size_t colStart, const bool horizontal, const size_t shipSize) {
    std::vector<Coord2D> coordinates;

    if (horizontal) {
        for (size_t i = 0; i < shipSize; i++) {
            coordinates.emplace_back(rowStart, colStart + i);
        }
    }
    else {
        for (size_t i = 0; i < shipSize; i++) {
            coordinates.emplace_back(rowStart + i, colStart);
        }
    }

    return coordinates;
}

/* Calculates the coordinates in between the starting and ending point. */
std::vector<Coord2D> Ship::CalculateBetweenCoordinates(const Coord2D& start, const Coord2D& end) {
    std::vector<Coord2D> coordinates;

    if (start.mRow == end.mRow) {
        size_t minCol = std::min(start.mCol, end.mCol);
        size_t maxCol = std::max(start.mCol, end.mCol);

        for (size_t col = minCol; col <= maxCol; ++col) {
            coordinates.emplace_back(start.mRow, col);
        }
    }
    else {
        size_t minRow = std::min(start.mRow, end.mRow);
        size_t maxRow = std::max(start.mRow, end.mRow);

        for (size_t row = minRow; row <= maxRow; ++row) {
            coordinates.emplace_back(row, start.mCol);
        }
    }

    return coordinates;
}