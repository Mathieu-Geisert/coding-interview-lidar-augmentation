# Contributing

## Adding an augmentation

1. Implement `augmentation::Augmentation` in `augmentation/include/augmentation/<name>.hpp` and `augmentation/src/<name>.cpp`.
2. Add a `static fromConfig(const common::Config&)` factory that reads the augmentation's parameters.
   Invalid parameters throw at construction time, so a bad config fails when the pipeline is built, not in the middle of training.
3. Register it in `augmentation/src/factory.cpp`.
4. Enable it from a pipeline config in `configs/`.

`apply()` is `const`.
One augmentation instance is shared by every sample, and by every data-loader thread.

## Conventions

- Configuration goes through `common::Config` (`common/config.hpp`).
- Logging goes through `LOG(level)` (`common/logging.hpp`), never `std::cout` / `std::cerr`.
- Check `common/` before writing a helper; if a helper is generic, add it there rather than in a `.cpp`.
- Depth semantics are documented in `common/depth_map.hpp`.
- Formatting: `clang-format` with the repository `.clang-format`.
- Every change comes with unit tests next to the code it tests.
