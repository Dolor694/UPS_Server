#include "Ship.h"

#include <stdexcept>

Ship::Ship(size_t size, size_t rowStart, size_t colStrat, bool horizontal) 
    : size_(size), hits_(0), isSunk_(false), coords_(CalculateCoordinates(rowStart, colStrat, horizontal, size)) {};

size_t Ship::GetSize() const {
    return size_;
}

size_t Ship::GetHits() const { 
    return hits_;
}
const std::vector<Coord2D>& Ship::GetCoords() const {
    return coords_;
}

bool Ship::IsDestroyed() const {
    return isSunk_;
}

bool Ship::Hit(const size_t amountOfHits) {
    hits_ += amountOfHits;

    if (hits_ >= size_) {
        Destroy();
    }

    return isSunk_;
}

void Ship::Destroy() {
    isSunk_ = true;
}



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
