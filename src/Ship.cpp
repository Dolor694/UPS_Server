#include "Ship.h"

#include <stdexcept>

Ship::Ship(size_t size, size_t rowStart, size_t colStrat, bool horizontal) 
    : size_(size), coords_(CalculateCoordinates(rowStart, colStrat, horizontal, size)) {};

Ship::Ship(const Coord2D& start, const Coord2D& end) {
    coords_ = CalculateBetweenCoordinates(start, end);

    size_ = coords_.size();
};

size_t Ship::GetSize() const noexcept {
    return size_;
}

size_t Ship::GetHits() const noexcept { 
    return hits_;
}
const std::vector<Coord2D>& Ship::GetCoords() const noexcept {
    return coords_;
}

bool Ship::IsDestroyed() const noexcept {
    return isSunk_;
}

bool Ship::Hit(const size_t amountOfHits) {
    hits_ += amountOfHits;

    if (hits_ >= size_) {
        Destroy();
    }

    return isSunk_;
}

void Ship::Destroy() noexcept {
    isSunk_ = true;
}

// PRIVATE FUNCTIONS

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


std::vector<Coord2D> Ship::CalculateBetweenCoordinates(const Coord2D& start, const Coord2D& end) {
    std::vector<Coord2D> coordinates;

    if (start.mRow == end.mRow) {
        size_t difference = end.mRow - start.mRow + 1;

        for (size_t i = 0; i < difference; i++) {
            coordinates.emplace_back(start.mRow, start.mCol + i);
        }
    }
    else {
        size_t difference = end.mCol - start.mCol + 1;

        for (size_t i = 0; i < difference; i++) {
            coordinates.emplace_back(start.mRow + i, start.mCol);
        }
    }

    return coordinates;
}