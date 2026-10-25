#pragma once

#include <vector>
#include <stdexcept>

template <typename T>
class Matrix {
public:

    /**
     * @brief The constructor for the generic matrix.
     * @param rows The amount of rows for the matrix.
     * @param cols The amount of columns for the matrix.
     * @param defaultValue The value used to initialize all elements of the matrix (defaults to T()).
     */
    Matrix(size_t rows, size_t cols, const T& defaultValue = T())
        : rows_(rows), cols_(cols), data_(rows, std::vector<T>(cols, defaultValue)) {}

    /**
     * @brief Getter for the rows_.
     * @return The amount of rows in the matrix.
     */
    size_t GetRows() const noexcept {
        return rows_; 
    }

    /**
     * @brief Getter for the cols_.
     * @return The amount of columns in the matrix.
     */
    size_t GetCols() const noexcept {
        return cols_; 
    }

    T& operator()(size_t row, size_t col) {
        if (row >= rows_ || col >= cols_) {
            throw std::out_of_range("Matrix indices out of bounds");
        }
        return data_[row][col];
    }

    const T& operator()(size_t row, size_t col) const {
        if (row >= rows_ || col >= cols_) {
            throw std::out_of_range("Matrix indices out of bounds");
        }
        return data_[row][col];
    }

private:
    size_t rows_;
    size_t cols_;
    std::vector<std::vector<T>> data_;
};