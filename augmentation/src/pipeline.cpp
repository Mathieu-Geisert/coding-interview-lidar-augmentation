#include "augmentation/pipeline.hpp"

#include <string>
#include <utility>

#include "augmentation/factory.hpp"
#include "common/logging.hpp"

namespace augmentation {

Pipeline::Pipeline(std::vector<std::unique_ptr<Augmentation>> stages)
    : stages_(std::move(stages)) {}

Pipeline Pipeline::fromConfig(const common::Config& config) {
  std::vector<std::unique_ptr<Augmentation>> stages;
  for (const std::string& name : config.getOr<std::vector<std::string>>("augmentations", {})) {
    stages.push_back(makeAugmentation(name, config.scoped(name)));
    common::log::info("Augmentation pipeline: added '", name, "'");
  }
  return Pipeline(std::move(stages));
}

void Pipeline::apply(common::DepthMap& map, Rng& rng) const {
  for (const auto& stage : stages_) {
    stage->apply(map, rng);
  }
  if (ring_shift_augmenter_ != nullptr) {
    ring_shift_augmenter_->doRingWalkShift(map);
  }
}

}  // namespace augmentation
