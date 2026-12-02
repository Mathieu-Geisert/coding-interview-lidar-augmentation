#include "augmentation/random_dropout.hpp"

#include <gtest/gtest.h>

#include <stdexcept>

namespace augmentation {
namespace {

using common::DepthMap;

TEST(RandomDropoutTest, ZeroProbabilityKeepsTheMap) {
  const DepthMap original = DepthMap::fromRows({{1.f, 2.f}, {3.f, 4.f}});
  DepthMap map = original;
  Rng rng(0);

  RandomDropout(0.0).apply(map, rng);

  EXPECT_EQ(map, original);
}

TEST(RandomDropoutTest, OneProbabilityDropsEveryPixel) {
  DepthMap map = DepthMap::fromRows({{1.f, 2.f}, {3.f, 4.f}});
  Rng rng(0);

  RandomDropout(1.0).apply(map, rng);

  EXPECT_EQ(map, DepthMap(2, 2, common::kNoReturn));
}

TEST(RandomDropoutTest, HandlesEmptyMap) {
  DepthMap map;
  Rng rng(0);

  RandomDropout(0.5).apply(map, rng);

  EXPECT_TRUE(map.empty());
}

TEST(RandomDropoutTest, RejectsInvalidProbability) {
  EXPECT_THROW(RandomDropout(-0.1), std::invalid_argument);
  EXPECT_THROW(RandomDropout(1.1), std::invalid_argument);
}

TEST(RandomDropoutTest, ReadsProbabilityFromConfig) {
  DepthMap map = DepthMap::fromRows({{1.f, 2.f}});
  Rng rng(0);

  RandomDropout::fromConfig(common::Config::fromString("probability: 1"))->apply(map, rng);

  EXPECT_EQ(map, DepthMap(1, 2, common::kNoReturn));
}

}  // namespace
}  // namespace augmentation
