#include "augmentation/random_dropout.hpp"

#include <stdexcept>
#include <string>

namespace augmentation {

RandomDropout::RandomDropout(double probability) : probability_(probability) {
  if (!(probability >= 0.0 && probability <= 1.0)) {
    throw std::invalid_argument("RandomDropout: probability must be in [0, 1], got " +
                                std::to_string(probability));
  }
}

std::unique_ptr<RandomDropout> RandomDropout::fromConfig(const common::Config& config) {
  return std::make_unique<RandomDropout>(config.get<double>("probability"));
}

void RandomDropout::apply(common::DepthMap& map, Rng& rng) const {
  std::bernoulli_distribution drop(probability_);
  for (float& depth : map.values()) {
    if (drop(rng)) {
      depth = common::kNoReturn;
    }
  }
}

}  // namespace augmentation
