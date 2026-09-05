# Repository Guidelines

## Project Structure & Module Organization

This repository is a C++23 CMake project split into three shared libraries:

- `common-src/` provides reusable utilities, containers, allocation helpers, and attribute support.
- `eventloop-src/` implements event loops and executors and links against `common`.
- `network-src/` contains channel and packet abstractions and also links against `common`.

Each module keeps public headers under `include/<module>/` and implementations under `source/<module>/`. Internal-only headers belong in an `internal/` subdirectory. CMake places binaries in `output/` and import/static libraries in `output/lib/`.

## Build, Test, and Development Commands

The build requires CMake 4.3 or newer, a C++23 compiler, and installed `mimalloc`, `spdlog`, and Abseil packages. Check `THIRD_LIBRARY_DIR` in the root `CMakeLists.txt`; its current defaults are machine-specific.

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
cmake --build build --config Release
```

The first command configures the project; the others build all three libraries. Multi-config generators such as Visual Studio use `--config` to choose the configuration. There is currently no executable target or automated test suite.

## Coding Style & Naming Conventions

Follow the existing C++ style: four-space indentation, braces on the same line, and declarations grouped inside `uranus` or `uranus::<module>` namespaces. Use PascalCase for classes and public methods (`EventLoop`, `BuildExecutor`), camelCase for local variables, and uppercase names for macros. Match type names and filenames, for example `ChannelOutboundInvoker.h` and `.cpp`. Prefer `#pragma once`, standard smart pointers, and the existing `DISABLE_COPY_MOVE` macro where ownership requires non-copyable objects. Do not hand-edit generated `*.export.h` headers.

## Testing Guidelines

No testing framework, test targets, or coverage threshold is configured. New behavior should include a CTest-integrated test target in a clearly named `tests/` directory. Name tests after the unit and behavior, such as `EventLoop_ShutdownStopsExecutors`, then run `ctest --test-dir build --output-on-failure`.

## Commit & Pull Request Guidelines

Current history consists only of `Initial commit` messages, so no established convention exists. Use short, imperative, scoped subjects such as `eventloop: fix executor shutdown`. Keep commits focused. Pull requests should explain the change and motivation, list build/test commands and results, call out dependency or ABI changes, and link relevant issues. Include screenshots only when a tooling or UI change makes them useful.
