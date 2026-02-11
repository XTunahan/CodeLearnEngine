# CodeLearnEngine

<p align="center">
  <img src=".github/CodeLearnEngine-splash.png" alt="CodeLearnEngine UI" width="80%"/>
</p>

CodeLearnEngine is a desktop app for structured coding practice, built with Qt/QML.
You can generate exercises, submit solutions, and receive scored feedback from different LLM providers.

## Features

- Task generation and solution review workflows
- Provider support: OpenAI, OpenRouter, Gemini, Ollama
- Conservative score adjustment layer for safer automated grading
- Local usage metrics (tokens and cost estimates)
- OS keychain secret storage for cloud providers

## Architecture

```text
QML UI -> Presentation Controllers -> Domain Logic
                                   -> Infrastructure Adapters
```

More details: [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)

## Tech Stack

- C++23
- Qt 6 (Core, Gui, Qml, Quick, QuickControls2, Network, Test)
- CMake 3.26+
- QtKeychain

## Build

Requirements:

- CMake 3.26+
- C++23-capable compiler
- Qt 6 development packages
- QtKeychain development package

Linux / macOS:

```bash
cmake -S . -B build
cmake --build build
./build/bin/CodeLearnEngine
```

Windows (MSVC):

```bash
cmake -S . -B build
cmake --build build --config Release
build/bin/Release/CodeLearnEngine.exe
```

## Tests

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

For multi-config generators:

```bash
ctest --test-dir build -C Release --output-on-failure
```

## Provider Setup

| Provider | Input in Settings | Secret handling |
| --- | --- | --- |
| OpenAI | API key | OS keychain |
| OpenRouter | API key | OS keychain |
| Gemini | API key | OS keychain |
| Ollama | Base URL (default `http://127.0.0.1:11434`) | Local config |

Notes:
- Credentials and endpoints are validated during model discovery.
- Ollama requires a running local server.

## Security and Data

- Non-Ollama secrets are stored via QtKeychain.
- App settings are stored in `config.local.json` under Qt's app config location.
- Usage statistics remain local to the application.

Licensing notes for dependencies and provider APIs: [`docs/LICENSING.md`](docs/LICENSING.md)

## License

MIT License. See [`LICENSE`](LICENSE).
