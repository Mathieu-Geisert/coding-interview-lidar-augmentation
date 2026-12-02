#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace common {

/// Dense, row-major 2D grid of values.
template <typename T>
class Grid {
 public:
  Grid() = default;

  Grid(std::size_t rows, std::size_t cols, const T& fill = T{})
      : rows_(rows), cols_(cols), values_(rows * cols, fill) {}

  /// Builds a grid from its rows. Throws std::invalid_argument if the rows have different lengths.
  static Grid fromRows(std::initializer_list<std::initializer_list<T>> rows) {
    const std::size_t cols = rows.size() == 0 ? 0 : rows.begin()->size();
    Grid grid(rows.size(), cols);
    std::size_t row_index = 0;
    for (const auto& row : rows) {
      if (row.size() != cols) {
        throw std::invalid_argument("Grid::fromRows: all rows must have the same length");
      }
      std::copy(row.begin(), row.end(), grid.row(row_index).begin());
      ++row_index;
    }
    return grid;
  }

  std::size_t rows() const { return rows_; }
  std::size_t cols() const { return cols_; }
  std::size_t size() const { return values_.size(); }
  bool empty() const { return values_.empty(); }

  /// Bounds-checked access. Throws std::out_of_range.
  T& at(std::size_t row, std::size_t col) {
    checkBounds(row, col);
    return values_[index(row, col)];
  }
  const T& at(std::size_t row, std::size_t col) const {
    checkBounds(row, col);
    return values_[index(row, col)];
  }

  /// Unchecked access.
  T& operator()(std::size_t row, std::size_t col) { return values_[index(row, col)]; }
  const T& operator()(std::size_t row, std::size_t col) const { return values_[index(row, col)]; }

  std::span<T> row(std::size_t row) { return {values_.data() + index(row, 0), cols_}; }
  std::span<const T> row(std::size_t row) const { return {values_.data() + index(row, 0), cols_}; }

  /// All values, row after row.
  std::span<T> values() { return values_; }
  std::span<const T> values() const { return values_; }

  friend bool operator==(const Grid&, const Grid&) = default;

 private:
  std::size_t index(std::size_t row, std::size_t col) const { return row * cols_ + col; }

  void checkBounds(std::size_t row, std::size_t col) const {
    if (row >= rows_ || col >= cols_) {
      throw std::out_of_range("Grid: (" + std::to_string(row) + ", " + std::to_string(col) +
                              ") is outside a " + std::to_string(rows_) + "x" +
                              std::to_string(cols_) + " grid");
    }
  }

  std::size_t rows_ = 0;
  std::size_t cols_ = 0;
  std::vector<T> values_;
};

}  // namespace common
