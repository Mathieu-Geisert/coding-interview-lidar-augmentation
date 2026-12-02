#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include "augmentation/augmentation.hpp"
#include "common/config.hpp"

namespace augmentation {

/// Creates the augmentation registered under `name`.
/// `config` holds that augmentation's parameters only (see Config::scoped()).
/// Throws common::ConfigError if `name` is not registered.
std::unique_ptr<Augmentation> makeAugmentation(std::string_view name, const common::Config& config);

/// Names accepted by makeAugmentation(), sorted.
std::vector<std::string_view> registeredAugmentations();

}  // namespace augmentation
