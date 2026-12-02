#include "common/grid.hpp"

#include <gtest/gtest.h>

#include <stdexcept>

namespace common {
namespace {

TEST(GridTest, FromRowsKeepsRowMajorOrder) {
  const Grid<int> grid = Grid<int>::fromRows({{1, 2, 3}, {4, 5, 6}});

  EXPECT_EQ(grid.rows(), 2);
  EXPECT_EQ(grid.cols(), 3);
  EXPECT_EQ(grid(0, 2), 3);
  EXPECT_EQ(grid(1, 0), 4);
  EXPECT_EQ(grid.row(1)[2], 6);
}

TEST(GridTest, FromRowsRejectsRaggedRows) {
  EXPECT_THROW(Grid<int>::fromRows({{1, 2}, {3}}), std::invalid_argument);
}

TEST(GridTest, EmptyGrid) {
  const Grid<int> grid = Grid<int>::fromRows({});

  EXPECT_TRUE(grid.empty());
  EXPECT_EQ(grid.rows(), 0);
  EXPECT_EQ(grid.cols(), 0);
}

TEST(GridTest, AtChecksBounds) {
  Grid<int> grid(2, 3);

  EXPECT_NO_THROW(grid.at(1, 2));
  EXPECT_THROW(grid.at(2, 0), std::out_of_range);
  EXPECT_THROW(grid.at(0, 3), std::out_of_range);
}

TEST(GridTest, Equality) {
  EXPECT_EQ(Grid<int>(2, 2, 7), Grid<int>::fromRows({{7, 7}, {7, 7}}));
  EXPECT_NE(Grid<int>(2, 2, 7), Grid<int>(1, 4, 7));
}

}  // namespace
}  // namespace common
