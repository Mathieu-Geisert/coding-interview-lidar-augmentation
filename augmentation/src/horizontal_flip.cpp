#include "augmentation/horizontal_flip.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace augmentation {

HorizontalFlip::HorizontalFlip(double probability) : probability_(probability) {
  if (!(probability >= 0.0 && probability <= 1.0)) {
    throw std::invalid_argument("HorizontalFlip: probability must be in [0, 1], got " +
                                std::to_string(probability));
  }
}

std::unique_ptr<HorizontalFlip> HorizontalFlip::fromConfig(const common::Config& config) {
  return std::make_unique<HorizontalFlip>(config.get<double>("probability"));
}

void HorizontalFlip::apply(common::DepthMap& map, Rng& rng) const {
  if (!std::bernoulli_distribution(probability_)(rng)) {
    return;
  }
  for (std::size_t row = 0; row < map.rows(); ++row) {
    std::ranges::reverse(map.row(row));
  }
}

}  // namespace augmentation
