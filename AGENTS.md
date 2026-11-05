# Repository Guidelines

## Project Structure & Module Organization

This C++23 project builds the Uranus libraries with CMake. Modules keep public headers in `<module>-src/include/<module>/` and implementations in `<module>-src/source/<module>/`:

- `common-src`: shared utilities, buffers, attributes, and containers.
- `recycler-src`: object recycling and allocation support.
- `pipeline-src`: header-only pipeline abstractions.
- `eventloop-src`: executors, event loops, and signal handling.
- `network-src`: Asio networking and SSL support.
- `actor-src`: actors, player/service pipelines, and asynchronous operations.
- `runtime-src`: gateway, login, and player runtime components.

Build artifacts go to `output/`, with archives under `output/lib/`. No dedicated tests or asset directory is currently defined.

## Build, Test, and Development Commands

Use CMake 4.3 or newer and a C++23-capable compiler. Install mimalloc, standalone Asio, spdlog, OpenSSL, Abseil, and yaml-cpp first. The root CMake file supplies platform-specific dependency prefixes; pass `-DCMAKE_PREFIX_PATH="/path/to/dependencies"` for additional locations.

```sh
cmake -S . -B .build_debug -DCMAKE_BUILD_TYPE=Debug
cmake --build .build_debug --parallel
cmake --build .build_debug --target actor --parallel
```

These commands configure a Debug build, build all libraries, and build the actor library with its dependencies. Reconfigure after adding files because sources are collected with CMake globs. There is no standalone executable or run command.

## Coding Style & Naming Conventions

Follow neighboring code: four-space indentation, opening braces on the same line, and `#pragma once` in headers. Use PascalCase for classes and their matching `.h`/`.cpp` filenames, trailing underscores for data members, and the existing `uranus::<module>` namespaces. Preserve local function naming conventions, including PascalCase operations and Asio-style names such as `get_executor`. Keep template implementations in headers or `.inl` files. No repository-wide formatter or lint configuration is present. CMake generates `*.export.h`; do not edit these manually.

## Testing Guidelines

No testing framework, CTest registration, or coverage threshold is configured. Build affected targets and document focused validation for behavior changes, especially asynchronous completion, cancellation, and object lifetime. If adding automated tests, explain the framework, execution command, and descriptive test names in the pull request.

## Commit & Pull Request Guidelines

Recent commits use short, imperative subjects such as `Add async actor error code`; follow that style. Pull requests should describe the behavior change, affected modules, and build or validation results. Link related issues when available and identify dependency or public API changes explicitly.
