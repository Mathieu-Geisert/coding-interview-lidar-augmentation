#pragma once

#include <memory>

#include "augmentation/augmentation.hpp"
#include "common/config.hpp"

namespace augmentation {

/// Turns each pixel into a "no return" independently with a fixed probability.
/// Simulates beams lost on absorbing or specular surfaces.
class RandomDropout final : public Augmentation {
 public:
  /// Throws std::invalid_argument unless 0 <= probability <= 1.
  explicit RandomDropout(double probability);

  /// Reads `probability`.
  static std::unique_ptr<RandomDropout> fromConfig(const common::Config& config);

  std::string_view name() const override { return "random_dropout"; }
  void apply(common::DepthMap& map, Rng& rng) const override;

 private:
  double probability_;
};

}  // namespace augmentation
