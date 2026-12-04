#include "augmentation/lidar_augmenter.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <span>
#include <vector>

namespace augmentation {

bool LidarAugmenter::loadConfig(const std::string& path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::cerr << "[LidarAugmenter] Could not open config file: " << path << std::endl;
    return false;
  }

  std::string line;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }
    size_t pos = line.find('=');
    if (pos == std::string::npos) {
      continue;
    }
    std::string key = line.substr(0, pos);
    std::string value = line.substr(pos + 1);

    if (key == "ring_shift.enabled") {
      shift_enabled_ = (value == "true" || value == "1");
    } else if (key == "ring_shift.steps") {
      try {
        shift_steps_ = std::stoi(value);
      } catch (...) {
        std::cerr << "[LidarAugmenter] Invalid value for ring_shift.steps: " << value << std::endl;
        shift_steps_ = 0;
      }
    } else if (key == "ring_shift.max_steps") {
      try {
        max_shift_steps_ = std::stoi(value);
      } catch (...) {
        std::cerr << "[LidarAugmenter] Invalid value for ring_shift.max_steps: " << value
                  << std::endl;
        max_shift_steps_ = 1000;
      }
    }
  }

  config_loaded_ = true;
  return true;
}

bool LidarAugmenter::validate() {
  if (!config_loaded_) {
    std::cerr << "[LidarAugmenter] validate() called before loadConfig()" << std::endl;
    return false;
  }
  if (shift_steps_ < 0) {
    std::cerr << "[LidarAugmenter] Negative shift steps, using absolute value" << std::endl;
    shift_steps_ = std::abs(shift_steps_);
  }
  // Large shifts are slow on big maps, so cap them.
  if (shift_steps_ > max_shift_steps_) {
    if (!warned_about_clamp_) {
      std::cerr << "[LidarAugmenter] Clamping shift steps to " << max_shift_steps_ << std::endl;
      warned_about_clamp_ = true;
    }
    shift_steps_ = max_shift_steps_;
  }
  validated_ = true;
  return true;
}

void LidarAugmenter::doRingWalkShift(common::DepthMap& map) {
  if (!shift_enabled_) {
    return;
  }
  if (!validated_) {
    if (!validate()) {
      return;
    }
  }
  if (shift_applied_) {
    // Avoid applying the augmentation twice.
    return;
  }

  rows_ = static_cast<int>(map.rows());
  cols_ = static_cast<int>(map.cols());

  replaceNanWithZero(map);
  stage_log_.push_back("sanitize");

  // A single row or column has no corners to turn at, so rotate it directly.
  if (rows_ == 1 || cols_ == 1) {
    std::span<float> line = map.values();
    int length = static_cast<int>(line.size());
    std::vector<float> shifted(line.size());
    for (int i = 0; i < length; ++i) {
      shifted[(i + shift_steps_) % length] = line[i];
    }
    std::copy(shifted.begin(), shifted.end(), line.begin());
    stage_log_.push_back("shift");
    shift_applied_ = true;
    return;
  }

  common::DepthMap result = map;
  for (int row = 0; row < rows_; ++row) {
    for (int col = 0; col < cols_; ++col) {
      std::pair<int, int> destination = moveAlongRingAndTurnAtCorners(row, col, shift_steps_);
      result.at(destination.first, destination.second) = map.at(row, col);
    }
  }
  map = result;
  stage_log_.push_back("shift");

  shift_applied_ = true;
}

int LidarAugmenter::getLayer(int row, int col) const {
  int layer = row;
  if (col < layer) {
    layer = col;
  }
  if (rows_ - 1 - row < layer) {
    layer = rows_ - 1 - row;
  }
  if (cols_ - 1 - col < layer) {
    layer = cols_ - 1 - col;
  }
  return layer;
}

LidarAugmenter::Direction LidarAugmenter::getStartDirection(int row, int col, int layer) const {
  int top = layer;
  int left = layer;
  int bottom = rows_ - 1 - layer;
  int right = cols_ - 1 - layer;

  if (row == top && col < right) {
    return RIGHT;
  }
  if (col == right && row < bottom) {
    return DOWN;
  }
  if (row == bottom && col > left) {
    return LEFT;
  }
  return UP;
}

std::pair<int, int> LidarAugmenter::moveAlongRingAndTurnAtCorners(int row, int col,
                                                                  int steps) const {
  int layer = getLayer(row, col);
  int top = layer;
  int left = layer;
  int bottom = rows_ - 1 - layer;
  int right = cols_ - 1 - layer;
  Direction direction = getStartDirection(row, col, layer);

  for (int step = 0; step < steps; ++step) {
    if (direction == RIGHT) {
      if (col == right) {
        direction = DOWN;
        row = row + 1;
      } else {
        col = col + 1;
      }
    } else if (direction == DOWN) {
      if (row == bottom) {
        direction = LEFT;
        col = col - 1;
      } else {
        row = row + 1;
      }
    } else if (direction == LEFT) {
      if (col == left) {
        direction = UP;
        row = row - 1;
      } else {
        col = col - 1;
      }
    } else if (direction == UP) {
      if (row == top) {
        direction = RIGHT;
        col = col + 1;
      } else {
        row = row - 1;
      }
    }
  }
  return {row, col};
}

void LidarAugmenter::replaceNanWithZero(common::DepthMap& map) {
  nan_count_ = 0;
  for (int row = 0; row < rows_; ++row) {
    for (int col = 0; col < cols_; ++col) {
      if (std::isnan(map.at(row, col))) {
        map.at(row, col) = 0.0f;
        nan_count_++;
      }
    }
  }
  if (nan_count_ > 0) {
    std::cerr << "[LidarAugmenter] Replaced " << nan_count_ << " NaN values with 0" << std::endl;
  }
}

}  // namespace augmentation
