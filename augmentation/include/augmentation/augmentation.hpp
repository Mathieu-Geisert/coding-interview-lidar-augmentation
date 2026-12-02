#pragma once

#include <random>
#include <string_view>

#include "common/depth_map.hpp"

namespace augmentation {

using Rng = std::mt19937_64;

/// One transformation applied to training depth maps.
///
/// Implementations hold their configuration only: a single instance is shared by every sample and
/// every data-loader thread, so apply() must not change the augmentation itself.
class Augmentation {
 public:
  virtual ~Augmentation() = default;

  /// Name used to enable the augmentation in pipeline configs.
  virtual std::string_view name() const = 0;

  /// Transforms `map` in place. Works on maps of any size, including empty ones.
  /// All randomness comes from `rng`, so a sample's augmentation is reproducible from its seed.
  virtual void apply(common::DepthMap& map, Rng& rng) const = 0;
};

}  // namespace augmentation
