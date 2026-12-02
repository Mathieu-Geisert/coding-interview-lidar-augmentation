# lidar-augmentation

Data augmentation for lidar depth maps used when training our perception models.

A depth map is an `M x N` grid of depths in meters (`common::DepthMap`).
The training data loader builds an `augmentation::Pipeline` from a config file and applies it to every sample.

## Layout

| Path            | Content                                                                   |
| --------------- | ------------------------------------------------------------------------- |
| `common/`       | Shared utilities: `Grid` / `DepthMap`, `Config`, logging, math helpers.   |
| `augmentation/` | The `Augmentation` interface, the augmentations, the factory, `Pipeline`. |
| `configs/`      | Pipeline configs used by the training jobs.                               |

## Build and test

```bash
cmake -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

GoogleTest is used from the system if installed, otherwise it is downloaded at configure time.

See [CONTRIBUTING.md](CONTRIBUTING.md) for conventions.
