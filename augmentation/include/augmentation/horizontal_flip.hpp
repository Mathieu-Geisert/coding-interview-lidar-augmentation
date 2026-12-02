#pragma once

#include <memory>

#include "augmentation/augmentation.hpp"
#include "common/config.hpp"

namespace augmentation {

/// Mirrors the map left to right with a fixed probability.
class HorizontalFlip final : public Augmentation {
 public:
  /// Throws std::invalid_argument unless 0 <= probability <= 1.
  explicit HorizontalFlip(double probability);

  /// Reads `probability`.
  static std::unique_ptr<HorizontalFlip> fromConfig(const common::Config& config);

  std::string_view name() const override { return "horizontal_flip"; }
  void apply(common::DepthMap& map, Rng& rng) const override;

 private:
  double probability_;
};

}  // namespace augmentation
