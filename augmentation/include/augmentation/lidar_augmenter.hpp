#pragma once

#include <string>
#include <utility>
#include <vector>

#include "common/depth_map.hpp"

namespace augmentation {

// Augmenter that applies a cyclic shift to the concentric rings of a lidar depth map.
//
// Each ring is treated as a 1D sequence read clockwise, and every value is moved by
// `steps` positions clockwise along its ring.
class LidarAugmenter {
 public:
  LidarAugmenter() = default;

  // Loads the ring shift parameters from a config file (one `key=value` per line).
  bool loadConfig(const std::string& path);

  // Validates the loaded parameters. Must be called after loadConfig().
  bool validate();

  // Shifts every ring of the depth map clockwise by the configured number of steps.
  void doRingWalkShift(common::DepthMap& map);

  void setShiftSteps(int steps) {
    shift_steps_ = steps;
    config_loaded_ = true;
  }
  void setMaxShiftSteps(int max_steps) { max_shift_steps_ = max_steps; }
  void setEnabled(bool enabled) { shift_enabled_ = enabled; }

  bool wasShiftApplied() const { return shift_applied_; }
  int getNanCount() const { return nan_count_; }

  // Exposed for testing.
  const std::vector<std::string>& getStageLog() const { return stage_log_; }

 private:
  enum Direction { RIGHT, DOWN, LEFT, UP };

  int getLayer(int row, int col) const;
  Direction getStartDirection(int row, int col, int layer) const;
  std::pair<int, int> moveAlongRingAndTurnAtCorners(int row, int col, int steps) const;
  void replaceNanWithZero(common::DepthMap& map);

  bool config_loaded_ = false;
  bool validated_ = false;
  bool shift_enabled_ = true;
  bool shift_applied_ = false;
  bool warned_about_clamp_ = false;

  int shift_steps_ = 0;
  int max_shift_steps_ = 1000;
  int rows_ = 0;
  int cols_ = 0;
  int nan_count_ = 0;

  std::vector<std::string> stage_log_;
};

}  // namespace augmentation
