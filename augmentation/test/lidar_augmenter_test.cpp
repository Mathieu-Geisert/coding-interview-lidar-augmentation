#include "augmentation/lidar_augmenter.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

namespace augmentation {
namespace {

using common::DepthMap;

TEST(LidarAugmenterTest, ShiftsExampleMapByOne) {
  DepthMap map = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(1);

  augmenter.doRingWalkShift(map);

  DepthMap expected = DepthMap::fromRows({
      {12, 1, 2, 3},
      {11, 4, 1, 4},
      {10, 3, 2, 5},
      {9, 8, 7, 6},
  });
  EXPECT_EQ(map, expected);
  EXPECT_TRUE(augmenter.wasShiftApplied());
}

TEST(LidarAugmenterTest, ZeroStepsKeepsTheMap) {
  DepthMap map = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(0);

  augmenter.doRingWalkShift(map);

  DepthMap expected = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  EXPECT_EQ(map, expected);
}

TEST(LidarAugmenterTest, ShiftsByTwo) {
  DepthMap map = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(2);

  augmenter.doRingWalkShift(map);

  DepthMap expected = DepthMap::fromRows({
      {11, 12, 1, 2},
      {10, 3, 4, 3},
      {9, 2, 1, 4},
      {8, 7, 6, 5},
  });
  EXPECT_EQ(map, expected);
}

TEST(LidarAugmenterTest, ShiftByFullTurnKeepsTheMap) {
  DepthMap map = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(12);

  augmenter.doRingWalkShift(map);

  DepthMap expected = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  EXPECT_EQ(map, expected);
}

TEST(LidarAugmenterTest, SingleRowShiftsRight) {
  DepthMap map = DepthMap::fromRows({{1, 2, 3, 4, 5}});
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(2);

  augmenter.doRingWalkShift(map);

  DepthMap expected = DepthMap::fromRows({{4, 5, 1, 2, 3}});
  EXPECT_EQ(map, expected);
}

TEST(LidarAugmenterTest, SingleColumnShiftsDown) {
  DepthMap map = DepthMap::fromRows({{1}, {2}, {3}, {4}});
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(1);

  augmenter.doRingWalkShift(map);

  DepthMap expected = DepthMap::fromRows({{4}, {1}, {2}, {3}});
  EXPECT_EQ(map, expected);
}

TEST(LidarAugmenterTest, NegativeStepsUseAbsoluteValue) {
  DepthMap map = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(-1);

  augmenter.doRingWalkShift(map);

  DepthMap expected = DepthMap::fromRows({
      {12, 1, 2, 3},
      {11, 4, 1, 4},
      {10, 3, 2, 5},
      {9, 8, 7, 6},
  });
  EXPECT_EQ(map, expected);
}

TEST(LidarAugmenterTest, LargeStepsAreClamped) {
  DepthMap map = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  DepthMap clamped_map = map;
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(5000);
  LidarAugmenter clamped_augmenter;
  clamped_augmenter.setShiftSteps(1000);

  augmenter.doRingWalkShift(map);
  clamped_augmenter.doRingWalkShift(clamped_map);

  EXPECT_EQ(map, clamped_map);
}

TEST(LidarAugmenterTest, DoesNotShiftTwice) {
  DepthMap map = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(1);

  augmenter.doRingWalkShift(map);
  augmenter.doRingWalkShift(map);

  DepthMap expected = DepthMap::fromRows({
      {12, 1, 2, 3},
      {11, 4, 1, 4},
      {10, 3, 2, 5},
      {9, 8, 7, 6},
  });
  EXPECT_EQ(map, expected);
}

TEST(LidarAugmenterTest, DisabledDoesNothing) {
  DepthMap map = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(1);
  augmenter.setEnabled(false);

  augmenter.doRingWalkShift(map);

  DepthMap expected = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  EXPECT_EQ(map, expected);
  EXPECT_FALSE(augmenter.wasShiftApplied());
}

TEST(LidarAugmenterTest, SanitizesNanBeforeShifting) {
  const float nan = std::numeric_limits<float>::quiet_NaN();
  DepthMap map = DepthMap::fromRows({
      {nan, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  LidarAugmenter augmenter;
  augmenter.setShiftSteps(1);

  augmenter.doRingWalkShift(map);

  EXPECT_EQ(augmenter.getNanCount(), 1);
  EXPECT_EQ(map.at(0, 1), 0.0f);
  ASSERT_EQ(augmenter.getStageLog().size(), 2u);
  EXPECT_EQ(augmenter.getStageLog()[0], "sanitize");
  EXPECT_EQ(augmenter.getStageLog()[1], "shift");
}

TEST(LidarAugmenterTest, LoadsConfigFile) {
  std::string path = std::filesystem::temp_directory_path() / "ring_shift_test.cfg";
  std::ofstream file(path);
  file << "ring_shift.enabled=true\n";
  file << "ring_shift.steps=1\n";
  file << "ring_shift.max_steps=1000\n";
  file.close();

  DepthMap map = DepthMap::fromRows({
      {1, 2, 3, 4},
      {12, 1, 2, 5},
      {11, 4, 3, 6},
      {10, 9, 8, 7},
  });
  LidarAugmenter augmenter;
  ASSERT_TRUE(augmenter.loadConfig(path));
  ASSERT_TRUE(augmenter.validate());

  augmenter.doRingWalkShift(map);

  DepthMap expected = DepthMap::fromRows({
      {12, 1, 2, 3},
      {11, 4, 1, 4},
      {10, 3, 2, 5},
      {9, 8, 7, 6},
  });
  EXPECT_EQ(map, expected);
}

TEST(LidarAugmenterTest, MissingConfigFileFails) {
  LidarAugmenter augmenter;
  EXPECT_FALSE(augmenter.loadConfig("/does/not/exist.cfg"));
}

}  // namespace
}  // namespace augmentation
