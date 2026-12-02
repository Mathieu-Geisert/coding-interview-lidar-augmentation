// Applies the training augmentation pipeline to synthetic depth maps, the same way the training
// data loader does:
//   - the pipeline is built once from the config,
//   - several worker threads share it,
//   - each sample gets its own RNG, seeded from the sample index, so it is reproducible.
//
// Usage: augment_samples [config]   (default: configs/training.cfg)

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <random>
#include <thread>
#include <vector>

#include "augmentation/lidar_augmenter.hpp"
#include "augmentation/pipeline.hpp"
#include "common/config.hpp"
#include "common/depth_map.hpp"
#include "common/logging.hpp"

namespace {

constexpr std::size_t kNumSamples = 1000;
constexpr std::size_t kNumWorkers = 4;
constexpr std::uint64_t kBaseSeed = 42;

/// Stands in for reading a sample from the dataset.
common::DepthMap loadSample(augmentation::Rng& rng) {
  common::DepthMap map(64, 96);
  std::uniform_real_distribution<float> depth(0.5f, 30.0f);
  for (float& value : map.values()) {
    value = depth(rng);
  }
  return map;
}

std::size_t countValidPixels(const common::DepthMap& map) {
  std::size_t count = 0;
  for (const float depth : map.values()) {
    count += common::isValidDepth(depth) ? 1 : 0;
  }
  return count;
}

void run(const std::filesystem::path& config_path) {
  augmentation::Pipeline pipeline =
      augmentation::Pipeline::fromConfig(common::Config::fromFile(config_path));
  common::log::info("Pipeline with ", pipeline.size(), " stages from ", config_path.string());

  augmentation::LidarAugmenter ring_shift;
  if (ring_shift.loadConfig("configs/ring_shift.cfg") && ring_shift.validate()) {
    pipeline.setRingShiftAugmenter(&ring_shift);
  }

  std::atomic<std::size_t> next_sample = 0;
  std::atomic<std::size_t> valid_pixels = 0;
  const auto worker = [&] {
    for (std::size_t index = next_sample++; index < kNumSamples; index = next_sample++) {
      augmentation::Rng rng(kBaseSeed + index);
      common::DepthMap map = loadSample(rng);
      pipeline.apply(map, rng);
      valid_pixels += countValidPixels(map);  // Stands in for handing the sample to the trainer.
    }
  };

  {
    std::vector<std::jthread> workers;
    for (std::size_t i = 0; i < kNumWorkers; ++i) {
      workers.emplace_back(worker);
    }
  }  // Joins the workers.

  common::log::info("Augmented ", kNumSamples, " samples, ", valid_pixels.load(), " valid pixels");
}

}  // namespace

int main(int argc, char** argv) {
  const std::filesystem::path config_path = argc > 1 ? argv[1] : "configs/training.cfg";
  try {
    run(config_path);
  } catch (const std::exception& error) {
    common::log::error(error.what());
    return 1;
  }
  return 0;
}
