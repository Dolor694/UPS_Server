#pragma once

#include <iostream>

class Coord2D {
public:
    size_t mRow;
    size_t mCol;

    Coord2D(size_t row, size_t col) : mRow(row), mCol(col) {}
};