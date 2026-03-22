# cmake-language-server

A Linux-first CMake language server implemented in C++17.

## Current status

This repository contains the initial server foundation:

- stdio JSON-RPC / LSP transport
- `initialize`, `shutdown`, `exit`
- document open/change/close tracking
- diagnostics for unbalanced parentheses
- document symbols for command invocations
- hover and completion for a small built-in command set
- JSONC configuration loading via `nlohmann/json`
- CPM-based dependency management
- `clangd`, `clang-tidy`, `clang-format`, CMake presets, and tests

The long-term plan still includes:

- vendoring selected CMake parser/frontend sources
- File API integration for workspace semantics
- broader LSP coverage

## Build

```bash
cmake --preset dev
cmake --build --preset build-dev
ctest --preset test-dev
```

## Run

```bash
./build/dev/cmake-language-server
```

The server uses stdio transport.

## Configuration

The server looks for `.cmake-language-server.jsonc` in the current working directory. The file is parsed with comment support enabled.

Example:

```jsonc
{
  // Optional explicit cmake executable path.
  "cmake_path": "/usr/bin/cmake",
  "enable_diagnostics": true,
  "enable_hover": true,
  "enable_completion": true,
  "build_directories": ["build"]
}
```
