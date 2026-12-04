#pragma once

#include <memory>
#include <vector>

#include "augmentation/augmentation.hpp"
#include "augmentation/lidar_augmenter.hpp"
#include "common/config.hpp"

namespace augmentation {

/// Ordered list of augmentations applied to every training sample.
class Pipeline {
 public:
  explicit Pipeline(std::vector<std::unique_ptr<Augmentation>> stages);

  /// Reads the ordered stage names from `augmentations`, and configures each stage from the keys
  /// under its name. For example:
  ///
  ///     augmentations: random_dropout, horizontal_flip
  ///     random_dropout.probability: 0.01
  ///     horizontal_flip.probability: 0.5
  ///
  /// Throws common::ConfigError or std::invalid_argument on an invalid config.
  static Pipeline fromConfig(const common::Config& config);

  /// Applies every stage, in order.
  void apply(common::DepthMap& map, Rng& rng) const;

  std::size_t size() const { return stages_.size(); }

  // Optional ring shift, applied after all the other stages.
  void setRingShiftAugmenter(LidarAugmenter* augmenter) { ring_shift_augmenter_ = augmenter; }

 private:
  std::vector<std::unique_ptr<Augmentation>> stages_;
  LidarAugmenter* ring_shift_augmenter_ = nullptr;
};

}  // namespace augmentation
