# Repository Guidelines

See [README.md](README.md) for the module overview, build and installation steps, and application integration.

## Working on a Change

- Check the relevant declarations, implementations, callers, and tests before changing behavior. When documentation and code disagree, verify the current behavior against the source and flag the discrepancy.
- Resolve routine implementation choices within the requested scope. Ask for clarification when the available evidence leaves a material choice about behavior, compatibility, or data loss.
- Preserve unrelated work in the checkout. Keep the diff focused and review it before reporting what changed, what you verified, and any remaining gaps.

## Project Structure & Module Organization

Uranus is a C++23 library project. Public headers live in `<module>-src/include/<module>/` and compiled implementations in `<module>-src/source/<module>/`.

- `common-src` provides attributes, buffers, queues, ID allocation, object recycling, and shared-library loading.
- `pipeline-src` provides header-only handler chains, contexts, and inbound/outbound traversal.
- `eventloop-src` schedules executors across workers. Each executor has a task queue. The loop manages timer ticks and shutdown signals.
- `network-src` provides standalone Asio channels, channel pipelines, codecs, I/O context pools, and TLS.
- `actor-src` defines envelopes, actor and world interfaces, player/service shells, and Asio-based operations in `actor/async/`.
- `runtime-src` assembles these components. It contains the application launcher, world engine, YAML configuration, gateway, login interface, and player/service managers.

`actor` links to `eventloop` and `network`. Concrete server modules and pipeline assembly belong in `runtime`, which links to `actor`. CMake provides `uranus::<module>` targets in the source build and the installed `uranus` package. Library binaries go to `output/` and archives to `output/lib/`, with configuration subdirectories when the generator uses them.

## Actor Execution and Lifetime

- Run CPU-intensive actor work on the existing event-loop workers. Each shell processes its queue serially, and different shells can run in parallel. Keep CPU work in this scheduling model without introducing a separate runtime thread pool.
- `DefaultExecutor::execute` can buffer work before executor registration and after registration while the loop is waiting for `run()`. It drops submissions once it observes executor termination or, for a registered executor, loop termination. Use `isRunning()` only to query current execution availability. Using it as a submission guard would discard valid startup work.
- Keep timer, session, and operation registry access in the owning shell. `inLoopThread()` checks executor identity because different shells can share a worker.
- `AsyncActorShell::get_executor()` returns an Asio `ExecutorAdapter`. It can execute inline in the owning shell. Cross-shell calls and `blocking.never` use `runInThread`, which queues a runnable envelope. `ActorCommonInboundHandler` handles runnables, actor tasks, and repeated ticks.
- `TickTimer::asyncWait`, `asyncWaitAt`, and `RemoteSession::remoteCall` use `asio::async_initiate` with completion tokens. Keep each timer or session alive through its single pending operation. Cancellation and destruction can invoke the handler inline. Mark completion and detach the owner before invoking user code so reentry and late envelopes cannot complete the same operation twice.
- `AsyncActorShell::dispose` detaches and destroys outstanding operations. Use RAII for cleanup because a suspended coroutine may never resume or receive `kShellShutdown`.

## Runtime Startup

- `ApplicationLauncher::run` parses flags, registers the built-in handlers in `PipelineHandlerFactory`, and registers `ConfigManager` before invoking the application's module-registration callback. The default configuration path is `config/server.yaml`. The `--config` flag overrides the YAML path. The gateway reads `config/server.crt` and `config/server.key` relative to the working directory.
- `GameWorldEngine` starts modules in registration order and calls their termination hooks in reverse order. Register module dependencies before their consumers. An application using `client.inbound.login` must register a concrete `LoginAuth` under the `LoginAuth` module name.
- Client, player, and service pipelines are assembled from ordered YAML handler lists. When changing a built-in handler name, check both the factory registration in `ApplicationLauncher` and the lists in `config/server.yaml`. The gateway's channel handlers use Asio coroutines. Actor work crosses into a shell through its queue.
- Check actual handler installation in both `PlayerManager` and `ServiceManager`. The sample YAML lists `actor.inbound.async`, but its registration in `ApplicationLauncher` is commented out. The managers skip unregistered handlers. To process responses, timeouts, and async results through `AsyncInboundAdapter`, register a concrete subclass implementing `handleAsyncResult`.
- Core services are instantiated from `service.core` at startup. Extended services are launched with `ServiceManager::launchService`, which reads `service.extend.<name>`. When changing the dynamic loading path, check `PlayerManager` for `CreatePlayer` and `DestroyPlayer` and `ServiceManager` for `CreateInstance` and `DestroyInstance`.

## Runtime Modules and Request Routing

- Runtime wiring guarantees that each required `ServerModule` is registered. Use the result of `GET_MODULE` directly. A missing module is a configuration or programming error and should surface at the point of use. Player and service lookups by target ID can legitimately fail and return the sender's `kRemoteTargetNotFound`.
- Outbound `sendRequest` returns the originating layer's error code for a synchronous routing failure. Forwarding handlers propagate that code. Once the destination is found, call `pushEnvelope` and return `{}`. Both `pushEnvelope` and `execute` return void, so success records the handoff attempt. Delivery and a response can still be lost during shutdown.
- On synchronous send failure, `RemoteSession` cancels with the original error, releases the operation and ID, and skips the timeout. Cancellation can resume the caller inline. Avoid accessing the session afterward.
- For a successfully submitted request, `AsyncInboundAdapter` discards the operation on the first response or timeout and reserves its ID until the other envelope arrives. Reusing the ID early could route a late envelope to a new request. A timer wait has only one timeout envelope and releases its ID immediately on consumption.

## Build, Test, and Development Commands

Use CMake 4.3 or newer and a C++23-capable compiler. Install mimalloc, standalone Asio, spdlog, OpenSSL, Abseil, and yaml-cpp. GoogleTest is required when `BUILD_TESTING` is enabled (the CTest default). The root CMake file supplies platform-specific dependency prefixes. Pass `-DCMAKE_PREFIX_PATH="/path/to/dependencies"` for additional locations.

```sh
cmake -S . -B .build_debug -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build .build_debug --config Debug --parallel
cmake -E copy_directory config .build_debug/tests/runtime/config
ctest --test-dir .build_debug -C Debug --output-on-failure
```

For a focused build, use `cmake --build .build_debug --config Debug --target actor --parallel` and substitute `runtime`, `eventloop_tests`, or `runtime_tests` as needed. Use `-DBUILD_TESTING=OFF` for a libraries-only build. Reconfigure after adding library source files because the module CMake files collect them with globs. Applications provide their own entry point and call `ApplicationLauncher::run`.

## Coding Style & Naming Conventions

Follow neighboring code with four-space indentation, opening braces on the same line, and `#pragma once` in headers. Use PascalCase for classes and their matching `.h`/`.cpp` filenames, trailing underscores for data members, and the existing `uranus::<module>` namespaces. Preserve local function naming conventions, including Asio-style names such as `get_executor`. Keep template implementations in headers or `.inl` files. CMake generates the `*.export.h` headers.

Keep straightforward logic local. Add or extract a helper without separate approval when it removes duplication, clarifies ownership, or isolates a testable behavior. Use the narrowest practical scope and keep implementation details out of the public API.

## Testing Guidelines

- Match validation to the change. For documentation edits, check referenced paths, symbols, and commands against the checkout and run `git diff --check`. For code changes, build the affected targets and run relevant tests. Expand coverage when shared headers or module boundaries change.
- `eventloop_tests` in `tests/eventloop/` covers executor registration and runnable delivery. The interactive Ctrl+C test is disabled by default.
- `runtime_tests` in `tests/runtime/` registers `RuntimeTest.DemoGameWorld`, a startup and shutdown smoke test. Run it with the sample YAML and TLS files under `config/` in its working directory. CTest uses the build tree's `tests/runtime/` directory. The sample gateway is configured to listen on port 9000. On Windows, the test's post-build copy uses `${THIRD_LIBRARY_DIR}/mimalloc/bin/mimalloc-redirect.dll`.
- Actor has no dedicated test target. The runtime smoke test covers startup and shutdown only. For async changes, report which paths were exercised directly, including inline execution, queued execution from another shell or thread, explicit cancellation, and shell disposal. For remote calls, check synchronous failure and both response/timeout orders.

## Commit & Pull Request Guidelines

Use short, imperative commit subjects that describe the change, such as `Preserve request IDs until late responses arrive`. Pull requests should describe the behavior change, affected modules, and build or validation results. Link related issues when available and identify dependency or public API changes explicitly.
