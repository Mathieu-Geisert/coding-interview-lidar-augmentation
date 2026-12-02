#pragma once

#include <cassert>
#include <concepts>

namespace common {

/// Remainder of `value / divisor`, always in [0, divisor), also for negative `value`.
/// Requires divisor > 0.
template <std::integral T>
constexpr T positiveMod(T value, T divisor) {
  assert(divisor > 0);
  const T remainder = value % divisor;
  return remainder < 0 ? remainder + divisor : remainder;
}

/// `numerator / divisor` rounded up. Requires numerator >= 0 and divisor > 0.
template <std::integral T>
constexpr T ceilDiv(T numerator, T divisor) {
  assert(numerator >= 0 && divisor > 0);
  return numerator / divisor + (numerator % divisor != 0 ? 1 : 0);
}

}  // namespace common
