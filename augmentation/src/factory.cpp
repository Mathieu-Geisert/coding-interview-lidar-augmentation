#include "augmentation/factory.hpp"

#include <functional>
#include <map>
#include <string>

#include "augmentation/horizontal_flip.hpp"
#include "augmentation/random_dropout.hpp"

namespace augmentation {
namespace {

using Factory = std::function<std::unique_ptr<Augmentation>(const common::Config&)>;

const std::map<std::string_view, Factory>& registry() {
  static const std::map<std::string_view, Factory> kRegistry = {
      {"horizontal_flip", &HorizontalFlip::fromConfig},
      {"random_dropout", &RandomDropout::fromConfig},
  };
  return kRegistry;
}

}  // namespace

std::unique_ptr<Augmentation> makeAugmentation(std::string_view name,
                                               const common::Config& config) {
  const auto it = registry().find(name);
  if (it == registry().end()) {
    throw common::ConfigError("Unknown augmentation '" + std::string(name) + "'");
  }
  return it->second(config);
}

std::vector<std::string_view> registeredAugmentations() {
  std::vector<std::string_view> names;
  for (const auto& [name, factory] : registry()) {
    names.push_back(name);
  }
  return names;
}

}  // namespace augmentation
