# Structure

Structure is a local-first macOS desktop IDE for C++ technical interview training, with secondary Python support. It is designed to behave like a strict but helpful interviewer, tutor, debugger, and spaced-repetition coach rather than an autocomplete tool.

The primary goal is not to give answers. The primary goal is to help you become capable of solving DSA problems without assistance.

## MVP Features

- Native Qt 6 / C++ desktop shell
- Four-panel IDE layout: problem, editor, test output, tutor/progress
- C++ and Python starter code support
- C++ sample and hidden test execution through `clang++`
- Python sample and hidden test execution through `python3`
- SQLite persistence for problems, attempts, settings, sessions, and review cards
- Built-in local problem pack with arrays, hashing, two pointers, sliding window, stack, binary search, graphs, trees, heaps, DP, intervals, and backtracking
- Mode selector for Learn, Interview, Debug, Speedrun, and Review
- Progressive hint ladder with dependency tracking
- Local OpenAI-compatible LLM chat endpoint integration
- Review card generation after each submitted attempt
- Basic progress dashboard and interview readiness estimate

## macOS Dependencies

Install Qt 6 and CMake. With Homebrew:

```bash
brew install cmake qt
```

If you installed Qt with the Qt Online Installer, the CMake prefix is usually the kit folder, for example:

```text
~/Qt/6.x.y/macos
```

You also need a C++ compiler. macOS Command Line Tools provide `clang++`:

```bash
xcode-select --install
```

SQLite is used through Qt SQL's SQLite driver.

## Build

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
```

With the Qt Online Installer path:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="$HOME/Qt/6.x.y/macos"
cmake --build build
```

Run the app:

```bash
open build/Structure.app
```

If you prefer launching the executable directly:

```bash
./build/Structure.app/Contents/MacOS/Structure
```

## Local LLM Server

Structure expects a local OpenAI-compatible chat endpoint.

Example endpoint:

```text
http://localhost:8080/v1/chat/completions
```

You may run a local model using llama.cpp, llama-cpp-python, Ollama, or another compatible server. Configure the endpoint and model name in Settings. The default model name is `gemma-4`, and the default endpoint is `http://localhost:8080/v1/chat/completions`.

Example llama.cpp-style server shape:

```bash
llama-server -m /path/to/model.gguf --port 8080
```

Ollama-compatible OpenAI endpoints often use:

```text
http://localhost:11434/v1/chat/completions
```

## How Problems Work

Built-in problems live in:

```text
src/data/seed_problems.json
```

Each problem includes:

- title, difficulty, tags
- stdin/stdout problem statement
- examples and constraints
- C++ and Python starter code
- sample tests and hidden local tests
- expected time and space complexity
- pattern metadata and teaching notes

To add a problem, add another object to the `problems` array and rebuild the app. Existing local databases seed only when empty, so delete the local app database if you want to reload seed data during development.

## Architecture

```text
src/
  app/          QApplication setup and styling
  ui/           Qt Widgets IDE panels
  core/         Problem, Attempt, TestCase, ReviewCard, Session models
  execution/    C++ and Python subprocess runners
  ai/           Local LLM client, prompt builder, tutor engine, hint ladder
  storage/      SQLite database and repositories
  analysis/     MVP static-analysis hooks
  data/         Seed problems and prompt templates
```

Code execution is intentionally local. C++ attempts are written to a temporary directory, compiled with `clang++`, executed with a timeout, and compared against expected stdout.

## Privacy

Structure is local-first. Your code, attempts, review cards, and interview practice history are stored locally on your machine. The app is designed to work with local LLMs and does not require cloud inference.

## Non-Goals

Structure does not include cloud sync, accounts, social features, scraping, company-named prep packs, browser extensions, voice mode, or mobile support in the MVP.
