#include "augmentation/horizontal_flip.hpp"

#include <gtest/gtest.h>

#include <stdexcept>

namespace augmentation {
namespace {

using common::DepthMap;

TEST(HorizontalFlipTest, MirrorsEachRow) {
  DepthMap map = DepthMap::fromRows({{1.f, 2.f, 3.f}, {4.f, 5.f, 6.f}});
  Rng rng(0);

  HorizontalFlip(1.0).apply(map, rng);

  EXPECT_EQ(map, DepthMap::fromRows({{3.f, 2.f, 1.f}, {6.f, 5.f, 4.f}}));
}

TEST(HorizontalFlipTest, ZeroProbabilityKeepsTheMap) {
  const DepthMap original = DepthMap::fromRows({{1.f, 2.f, 3.f}});
  DepthMap map = original;
  Rng rng(0);

  HorizontalFlip(0.0).apply(map, rng);

  EXPECT_EQ(map, original);
}

TEST(HorizontalFlipTest, HandlesEmptyMap) {
  DepthMap map;
  Rng rng(0);

  HorizontalFlip(1.0).apply(map, rng);

  EXPECT_TRUE(map.empty());
}

TEST(HorizontalFlipTest, RejectsInvalidProbability) {
  EXPECT_THROW(HorizontalFlip(2.0), std::invalid_argument);
}

}  // namespace
}  // namespace augmentation
