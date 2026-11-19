# Repository Guidelines

## Project Structure & Module Organization

Uranus is a C++23 library project. Public headers live in `<module>-src/include/<module>/` and compiled implementations in `<module>-src/source/<module>/`.

- `common-src` provides attributes, buffers, queues, ID allocation, object recycling, and shared-library loading.
- `pipeline-src` provides header-only handler chains, contexts, and inbound/outbound traversal.
- `eventloop-src` schedules executors across workers. Each executor has a task queue. The loop manages timer ticks and shutdown signals.
- `network-src` provides standalone Asio channels, channel pipelines, codecs, I/O context pools, and TLS.
- `actor-src` defines envelopes, actor and world interfaces, player/service shells, and the actor coroutine types in `actor/async/`.
- `runtime-src` assembles these components. It contains the application launcher, world engine, YAML configuration, gateway, login interface, and player/service managers.

`actor` links to `eventloop` and `network`. Concrete server modules and pipeline assembly belong in `runtime`, which links to `actor`. Library binaries go to `output/` and archives to `output/lib/`, with configuration subdirectories when the generator uses them.

## Actor Execution and Lifetime

- Run CPU-intensive actor work on the existing event-loop workers. Each shell processes its queue serially, and different shells can run in parallel. Keep CPU work in this scheduling model without introducing a separate runtime thread pool.
- `DefaultExecutor::execute` can buffer work before executor registration and after registration while the loop is waiting for `run()`. It drops submissions once it observes executor termination or, for a registered executor, loop termination. Use `isRunning()` only to query current execution availability. Using it as a submission guard would discard valid startup work.
- Each shell is an executor. `inLoopThread()` checks the identity of the current executor. Another shell can run on the same worker. Start actor coroutines and operate on their timers and sessions in the owning shell's context.
- `AsyncActorShell::spawnCoroutine` accepts an `Awaitable<void>` or a callable returning one. Outside the owning shell it queues the launch through `runInThread`. This lets `onStart` submit even a coroutine that completes on its first resume. Its body runs in the shell context. The shell tracks detached root handles. The awaiter in each parent owns its awaited child frame.
- Adapt callbacks with `asyncInitiate` in `actor/async/AsyncInitate.h`. External code can move a `CompletionHandler` to another thread and dispatch a result once. Dispatch resumes the caller inline in the owning shell and uses `runInThread` from other contexts. Keep this bridge independent of operation IDs. A single result is returned directly and multiple results form a tuple.
- A `TickTimer` or `RemoteSession` supports one pending operation per instance. Keep the instance alive through the wait. Explicit cancellation and destruction both cancel its pending operation.
- Shell removal prioritizes prompt shutdown. Disposal cancels registered operations with `kShellShutdown` and destroys remaining root frames. At every suspension point, business code must allow for frame destruction without resumption. Use RAII for required resource cleanup. If the coroutine receives `kShellShutdown`, finish cleanup and return promptly.
- `runInThread` submits a runnable envelope. Check both player and service pipeline assembly when changing delivery. `ActorCommonInboundHandler` handles runnables, actor tasks, and repeated ticks. `AsyncInboundHandler` consumes timeout and response envelopes.

## Runtime Startup

`ApplicationLauncher::run` registers `ConfigManager` before invoking the application's module-registration callback. The default configuration path is `config/server.yaml`. `GameWorldEngine` starts modules in registration order and calls their termination hooks in reverse order. The gateway's channel handlers use Asio coroutines. Actor work crosses into a shell through its queue.

## Runtime Modules and Request Routing

- Runtime wiring guarantees that each required `ServerModule` is registered. Use the result of `GET_MODULE` directly. A missing module is a configuration or programming error and should surface at the point of use. Player and service lookups by target ID can legitimately fail and return the sender's `kRemoteTargetNotFound`.
- Outbound `sendRequest` returns the originating layer's error code for a synchronous routing failure. Forwarding handlers propagate that code. Once the destination is found, call `pushEnvelope` and return `{}`. Both `pushEnvelope` and `execute` return void, so success records the handoff attempt. Delivery and a response can still be lost during shutdown.
- On a synchronous send error, `RemoteSession` cancels the pending operation with that error and skips the response timeout. Cancellation can resume the caller inline. Dispatching a second completion would resume it twice.

## Build, Test, and Development Commands

Use CMake 4.3 or newer and a C++23-capable compiler. Install mimalloc, standalone Asio, spdlog, OpenSSL, Abseil, and yaml-cpp. GoogleTest is required when `BUILD_TESTING` is enabled (the CTest default). The root CMake file supplies platform-specific dependency prefixes. Pass `-DCMAKE_PREFIX_PATH="/path/to/dependencies"` for additional locations.

```sh
cmake -S . -B .build_debug -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build .build_debug --config Debug --parallel
ctest --test-dir .build_debug -C Debug --output-on-failure
```

For a focused build, use `cmake --build .build_debug --config Debug --target actor --parallel` and substitute `runtime` or `eventloop_tests` as needed. Use `-DBUILD_TESTING=OFF` for a libraries-only build. Reconfigure after adding library source files because the module CMake files collect them with globs. Applications provide their own entry point and call `ApplicationLauncher::run`.

## Coding Style & Naming Conventions

Follow neighboring code with four-space indentation, opening braces on the same line, and `#pragma once` in headers. Use PascalCase for classes and their matching `.h`/`.cpp` filenames, trailing underscores for data members, and the existing `uranus::<module>` namespaces. Preserve local function naming conventions, including Asio-style names such as `get_executor`. Keep template implementations in headers or `.inl` files. CMake generates the `*.export.h` headers.

## Testing Guidelines

The registered GoogleTest suite lives in `tests/eventloop/`. It covers executor registration and runnable delivery. The interactive Ctrl+C test is disabled by default. Actor and runtime have no dedicated test targets yet. For changes in those modules, document how the affected path was checked. For coroutine changes, distinguish same-shell completion, cross-thread completion, explicit cancellation, and shell shutdown in the validation.

## Commit & Pull Request Guidelines

Recent commits use short, imperative subjects such as `Add async actor error code`; follow that style. Pull requests should describe the behavior change, affected modules, and build or validation results. Link related issues when available and identify dependency or public API changes explicitly.
