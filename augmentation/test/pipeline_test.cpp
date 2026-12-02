#include "augmentation/pipeline.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "augmentation/factory.hpp"

namespace augmentation {
namespace {

using common::DepthMap;

/// Records the order in which stages run.
class RecordingStage final : public Augmentation {
 public:
  RecordingStage(std::string name, std::vector<std::string>* calls)
      : name_(std::move(name)), calls_(calls) {}

  std::string_view name() const override { return name_; }
  void apply(DepthMap&, Rng&) const override { calls_->push_back(name_); }

 private:
  std::string name_;
  std::vector<std::string>* calls_;
};

TEST(PipelineTest, AppliesStagesInOrder) {
  std::vector<std::string> calls;
  std::vector<std::unique_ptr<Augmentation>> stages;
  stages.push_back(std::make_unique<RecordingStage>("first", &calls));
  stages.push_back(std::make_unique<RecordingStage>("second", &calls));
  const Pipeline pipeline(std::move(stages));
  DepthMap map(2, 2, 1.f);
  Rng rng(0);

  pipeline.apply(map, rng);

  EXPECT_EQ(calls, (std::vector<std::string>{"first", "second"}));
}

TEST(PipelineTest, BuildsStagesFromConfig) {
  const Pipeline pipeline = Pipeline::fromConfig(common::Config::fromString(R"(
    augmentations: horizontal_flip, random_dropout
    horizontal_flip.probability: 1
    random_dropout.probability: 0
  )"));
  DepthMap map = DepthMap::fromRows({{1.f, 2.f}});
  Rng rng(0);

  pipeline.apply(map, rng);

  EXPECT_EQ(pipeline.size(), 2);
  EXPECT_EQ(map, DepthMap::fromRows({{2.f, 1.f}}));
}

TEST(PipelineTest, NoAugmentationsKey) {
  EXPECT_EQ(Pipeline::fromConfig(common::Config()).size(), 0);
}

TEST(PipelineTest, UnknownAugmentationThrows) {
  EXPECT_THROW(Pipeline::fromConfig(common::Config::fromString("augmentations: blur")),
               common::ConfigError);
}

TEST(PipelineTest, MissingParameterThrows) {
  EXPECT_THROW(Pipeline::fromConfig(common::Config::fromString("augmentations: random_dropout")),
               common::ConfigError);
}

TEST(FactoryTest, ListsRegisteredAugmentations) {
  EXPECT_EQ(registeredAugmentations(),
            (std::vector<std::string_view>{"horizontal_flip", "random_dropout"}));
}

}  // namespace
}  // namespace augmentation
