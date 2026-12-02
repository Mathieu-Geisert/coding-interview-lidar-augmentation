# lidar-augmentation

Data augmentation for the lidar depth maps used to train our perception models.

The training data loader reads a pipeline config, builds an `augmentation::Pipeline` from it once, and applies that pipeline to every depth map it loads, from several threads at once.

```
configs/training.cfg ──► Pipeline::fromConfig() ──► Pipeline ──► apply(map, rng) on every sample
                              │
                              └─ for each name in "augmentations":
                                   makeAugmentation(name, config.scoped(name))   (factory.cpp)
                                     └─ <Augmentation>::fromConfig(...)          (throws on bad config)
```

## How it is used

[`tools/augment_samples.cpp`](tools/augment_samples.cpp) runs the pipeline exactly as the training data loader does, on synthetic depth maps:

```cpp
const augmentation::Pipeline pipeline =
    augmentation::Pipeline::fromConfig(common::Config::fromFile(config_path));  // once

// In each of several worker threads, for every sample:
augmentation::Rng rng(kBaseSeed + index);  // one RNG per sample: reproducible
common::DepthMap map = loadSample(rng);
pipeline.apply(map, rng);                  // same const pipeline, shared by all threads
```

Everything is configured through the config file: enabling an augmentation means adding its name to `augmentations`, and the program itself doesn't change.

```bash
./build/tools/augment_samples configs/training.cfg
```

## Repository layout

```
common/                         Shared utilities, usable by any module.
  include/common/
    grid.hpp                    Grid<T>: dense row-major 2D grid.
    depth_map.hpp               DepthMap, kNoReturn, isValidDepth().
    config.hpp                  Config: typed key/value configuration.
    logging.hpp                 log::debug/info/warn/error, pluggable log sink.
    math.hpp                    Integer helpers: positiveMod(), ceilDiv().
  src/                          Implementations.
  test/                         Unit tests.
augmentation/                   The augmentation framework and the augmentations.
  include/augmentation/
    augmentation.hpp            Augmentation: the interface every augmentation implements.
    random_dropout.hpp          RandomDropout: drops each pixel with a probability.
    horizontal_flip.hpp         HorizontalFlip: mirrors the map with a probability.
    factory.hpp                 makeAugmentation(): name -> augmentation.
    pipeline.hpp                Pipeline: ordered list of augmentations.
  src/                          Implementations, plus the registry in factory.cpp.
  test/                         Unit tests.
configs/
  training.cfg                  Pipeline used by the training jobs.
tools/
  augment_samples.cpp           Runs the pipeline the way the training data loader does.
```

## `common/`: shared utilities

Check here before writing a helper. If you need a generic helper that is missing, add it here (with tests) rather than as a local function in a `.cpp`.

### `Grid<T>` and `DepthMap` (`grid.hpp`, `depth_map.hpp`)

`Grid<T>` is a dense, row-major 2D grid. `DepthMap` is `Grid<float>`, with depths in meters.

```cpp
common::DepthMap map(480, 640, 0.0f);             // rows, cols, fill value
auto small = common::DepthMap::fromRows({{1, 2}, {3, 4}});

map.rows(); map.cols(); map.size(); map.empty();
map(r, c) = 2.5f;                                 // unchecked access
map.at(r, c);                                     // bounds-checked, throws std::out_of_range
std::span<float> row = map.row(r);                // one row, contiguous
std::span<float> all = map.values();              // every value, row after row
map == other;                                     // same shape and same values
```

Depth semantics, which every augmentation must respect:

| Value               | Meaning                                                                                |
| ------------------- | -------------------------------------------------------------------------------------- |
| finite and `> 0`    | A measured depth.                                                                      |
| `common::kNoReturn` | The beam got no echo (value `0`). This is real information, not missing data.          |
| NaN or inf          | Can appear on corrupted upstream packets.                                              |

Use `common::isValidDepth(depth)` to test for a real measurement, rather than comparing against specific values.

### `Config` (`config.hpp`)

All configuration goes through `common::Config`. The text format is one `key: value` per line, with dotted keys, `#` comments, and comma-separated lists:

```
# configs/training.cfg
augmentations: random_dropout, horizontal_flip
random_dropout.probability: 0.01
horizontal_flip.probability: 0.5
```

```cpp
auto config = common::Config::fromFile("configs/training.cfg");   // or Config::fromString(text)

config.get<double>("random_dropout.probability");     // throws ConfigError if missing or invalid
config.getOr<int>("some.key", 3);                     // fallback only if the key is missing
config.get<std::vector<std::string>>("augmentations");
config.contains("some.key");

common::Config dropout = config.scoped("random_dropout");
dropout.get<double>("probability");                   // same value as above, prefix removed
```

Supported types are `bool` (`true` / `false`), integers, floating point, `std::string`, and `std::vector` of those.
Parsing is strict: `12abc` is not a valid `int`, duplicate keys and malformed lines throw `common::ConfigError`.

### Logging (`logging.hpp`)

```cpp
common::log::info("Loaded ", count, " samples");
common::log::warn("Dropped packet ", id);
```

Each call writes one line, made of its arguments streamed one after the other. `debug`, `info`, `warn` and `error` set the level.
Output goes to stderr by default; `common::log::setSink()` redirects it, for example to capture logs in a test.
Never write to `std::cout` / `std::cerr` directly.

### Math helpers (`math.hpp`)

```cpp
common::positiveMod(-1, 5);   // 4: remainder always in [0, divisor), also for negative values
common::ceilDiv(9, 4);        // 3: integer division rounded up
```

## `augmentation/`: the framework

### The `Augmentation` interface (`augmentation.hpp`)

```cpp
class Augmentation {
 public:
  virtual ~Augmentation() = default;
  virtual std::string_view name() const = 0;                            // name used in configs
  virtual void apply(common::DepthMap& map, Rng& rng) const = 0;        // transforms map in place
};
```

The contract every implementation follows:

- **Configured once, then immutable.** All parameters are read and validated when the object is built. A bad config throws at that point, so it fails when the pipeline is built, not hours into training.
- **`apply()` is `const` and keeps no state between calls.** A single instance is shared by every sample and by every data-loader thread.
- **All randomness comes from the `rng` argument,** so a sample's augmentation is reproducible from its seed.
- **Any map size works,** including empty maps.
- **Depth semantics are preserved** (see the table above): an augmentation only changes values when that is its purpose.

### Existing augmentations

| Name              | Class            | Parameters                | Effect                                                      |
| ----------------- | ---------------- | ------------------------- | ----------------------------------------------------------- |
| `random_dropout`  | `RandomDropout`  | `probability` in [0, 1]   | Sets each pixel to `kNoReturn` independently.               |
| `horizontal_flip` | `HorizontalFlip` | `probability` in [0, 1]   | Mirrors the whole map left to right.                        |

`random_dropout.hpp` / `.cpp` is the simplest complete example to copy.

### Factory and pipeline (`factory.hpp`, `pipeline.hpp`)

- `makeAugmentation(name, config)` looks `name` up in the registry in `factory.cpp` and calls that augmentation's `fromConfig`. `config` holds only that augmentation's keys (`config.scoped(name)`).
- `Pipeline::fromConfig(config)` reads the ordered list `augmentations` and builds one stage per name. `Pipeline::apply(map, rng)` runs every stage in order.
- The pipeline knows nothing about specific augmentations: adding one never requires changing `Pipeline`.

### Adding an augmentation

1. Create `augmentation/include/augmentation/<name>.hpp` and `augmentation/src/<name>.cpp`:

   ```cpp
   class MyAugmentation final : public Augmentation {
    public:
     explicit MyAugmentation(double strength);                                 // validates, throws
     static std::unique_ptr<MyAugmentation> fromConfig(const common::Config& config);

     std::string_view name() const override { return "my_augmentation"; }
     void apply(common::DepthMap& map, Rng& rng) const override;

    private:
     double strength_;
   };
   ```

2. Register it in the registry in `augmentation/src/factory.cpp`: `{"my_augmentation", &MyAugmentation::fromConfig}`.
3. Add the source and test files to `augmentation/CMakeLists.txt`.
4. Add tests in `augmentation/test/<name>_test.cpp`.
5. Enable it in a pipeline config:

   ```
   augmentations: random_dropout, my_augmentation, horizontal_flip
   my_augmentation.strength: 0.3
   ```

## Build and test

```bash
cmake -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Requires CMake 3.20+ and a C++20 compiler. GoogleTest is used from the system if installed, otherwise it is downloaded at configure time.

See [CONTRIBUTING.md](CONTRIBUTING.md) for code conventions.
