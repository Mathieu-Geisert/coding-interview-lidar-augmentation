#pragma once

#include <cmath>

#include "common/grid.hpp"

namespace common {

/// Lidar depth image, in meters.
///
/// A pixel holds either a measured depth (finite and > 0) or kNoReturn when the beam got no echo.
/// Upstream stages may also leave NaN or inf on corrupted packets; use isValidDepth() rather than
/// comparing against a specific value.
using DepthMap = Grid<float>;

/// Depth of a pixel whose beam got no echo.
inline constexpr float kNoReturn = 0.0f;

/// True if `depth` is an actual measurement.
inline bool isValidDepth(float depth) { return std::isfinite(depth) && depth > 0.0f; }

}  // namespace common
