# Contributing

Thanks for helping improve Structure.

## Development Setup

Structure is a Qt 6 and CMake desktop app.

```bash
brew install cmake qt
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
ctest --test-dir build --output-on-failure
```

If you use the Qt Online Installer instead of Homebrew, set `CMAKE_PREFIX_PATH`
to your local Qt kit directory.

## Guidelines

- Keep Structure local-first. Do not add cloud services, telemetry, accounts,
  or external inference dependencies without a clear opt-in design.
- Do not commit local databases, Ollama logs, build outputs, app bundles, or
  machine-specific IDE settings.
- Add focused smoke tests for behavior changes, especially editor behavior,
  problem seeding, execution, persistence, and tutor prompting.
- Keep built-in problems original and self-contained.

## Pull Requests

Please include:

- a short description of what changed
- why the change matters
- the validation you ran
