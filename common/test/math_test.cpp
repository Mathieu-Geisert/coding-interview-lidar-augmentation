#include "common/math.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include "common/depth_map.hpp"

namespace common {
namespace {

TEST(MathTest, PositiveModWrapsNegativeValues) {
  EXPECT_EQ(positiveMod(7, 5), 2);
  EXPECT_EQ(positiveMod(-1, 5), 4);
  EXPECT_EQ(positiveMod(-5, 5), 0);
  EXPECT_EQ(positiveMod(0, 1), 0);
}

TEST(MathTest, CeilDiv) {
  EXPECT_EQ(ceilDiv(0, 4), 0);
  EXPECT_EQ(ceilDiv(8, 4), 2);
  EXPECT_EQ(ceilDiv(9, 4), 3);
}

TEST(DepthMapTest, IsValidDepth) {
  EXPECT_TRUE(isValidDepth(1.5f));
  EXPECT_FALSE(isValidDepth(kNoReturn));
  EXPECT_FALSE(isValidDepth(-1.0f));
  EXPECT_FALSE(isValidDepth(std::numeric_limits<float>::quiet_NaN()));
  EXPECT_FALSE(isValidDepth(std::numeric_limits<float>::infinity()));
}

}  // namespace
}  // namespace common
