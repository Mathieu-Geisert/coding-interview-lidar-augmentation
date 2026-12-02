# Contributing

The [README](README.md) describes what already exists in the repository and how to add an augmentation. Read it first.

## Conventions

- Reuse what is in `common/`: configuration through `common::Config`, logging through `common::log`, depth checks through `common::isValidDepth`, and the math helpers. Don't add a parallel mechanism.
- New augmentations implement `augmentation::Augmentation` and are registered in the factory. `Pipeline` does not special-case any augmentation.
- Invalid configuration throws when the object is built; it is never silently replaced by a default.
- Formatting: `clang-format` with the repository `.clang-format`.
- Every change comes with unit tests next to the code it tests.
