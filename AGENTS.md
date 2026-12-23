# Repository Guidelines

See [README.md](README.md) for the module overview, build and installation steps, and application integration.

## Tool Preferences

- On Windows, prefer PowerShell 7 (`pwsh`). If a recently installed tool is missing from the current shell, check the user and machine PATH entries or open a fresh shell.
- Prefer an IDE MCP server for project file operations it supports. When no IDE MCP tool supports the operation, or when locating files outside the project, prefer `rg` for text and symbol searches, `fd` for file and directory names, and `jq` for JSON queries. Scope external searches to the relevant directories.
- If a preferred tool is unavailable, use an equivalent such as `rg --files` for file discovery or PowerShell's `ConvertFrom-Json` for JSON.

## Working on a Change

- Check the relevant declarations, implementations, callers, and tests before changing behavior. When documentation and code disagree, verify the current behavior against the source and flag the discrepancy.
- Resolve routine implementation choices within the requested scope. Ask for clarification when the available evidence leaves a material choice about behavior, compatibility, or data loss.
- Preserve unrelated work in the checkout. Keep the diff focused and review it before reporting what changed, what you verified, and any remaining gaps.

## Project Structure & Module Organization

Uranus is a C++23 game server runtime. Applications supply the entry point, authentication, and player and service implementations. Public headers live in `<module>-src/include/<module>/` and compiled implementations in `<module>-src/source/<module>/`. Check headers and `internal/*.inl` for template implementations.

| Directory | Direct Uranus dependencies | Responsibilities |
| --- | --- | --- |
| `common-src/` | None | Attributes, buffers, concurrent queues, ID allocation, recycling, and shared-library loading. |
| `pipeline-src/` | None | Header-only handler chains and contexts. `DefaultFixedPipeline` uses event masks to traverse inbound handlers forward and outbound handlers backward. |
| `eventloop-src/` | `common` | `DefaultEventLoop` schedules ready executors across workers and manages ticks and shutdown signals. `DefaultExecutor` queues and processes work in batches. |
| `network-src/` | `common`, `pipeline` | Standalone Asio channels, channel pipelines, `MessageCodec`, I/O context pools, and TLS. |
| `actor-src/` | `eventloop`, `network` | `GameWorld`, `ServerModule`, `Envelope`, `PackageCodec`, player and service shells and their pipelines, and Asio operations in `actor/async/`. |
| `runtime-src/` | `actor` | `ApplicationLauncher`, `GameWorldEngine`, YAML configuration, gateway, login interface, player and service managers, and handler registration and assembly. |

The root `CMakeLists.txt` selects dependencies, modules, and tests. Each module defines a `uranus::<module>` alias. Five targets build shared libraries and `pipeline` is an interface target. For installed package changes, check `runtime-src/CMakeLists.txt` and `cmake/uranusConfig.cmake.in` together. The installed targets use the same namespace.

## Actor Execution and Lifetime

- `DefaultGameWorld` uses `DefaultEventLoop<Envelope>`. `PlayerShell` and `ServiceShell` inherit from `AsyncActorShell` and execute envelopes serially per shell. Different shells can run in parallel. Keep CPU-intensive actor work on the existing event-loop workers without adding a runtime thread pool.
- `initialPlayer`, `initialService`, and `AbstractActorShell::start` fire lifecycle events directly on the caller's thread. Core services start before the worker loop runs. Use `runInThread` for work that needs the owning executor.
- `DefaultExecutor::execute` can buffer work before executor registration and after registration while the loop is waiting for `run()`. It drops submissions once it observes executor termination or, for a registered executor, loop termination. Use `isRunning()` only to query current execution availability. Using it as a submission guard would discard valid startup work.
- Keep timer, session, and operation registry access in the owning shell. `inLoopThread()` checks executor identity because different shells can share a worker.
- `AsyncActorShell::get_executor()` returns an Asio `ExecutorAdapter`. It can execute inline in the owning shell. Cross-shell calls and `blocking.never` use `runInThread`, which queues a runnable envelope. See `PlayerRebindInboundHandler::channelRebind` for `asio::co_spawn` with a shell executor and `TickTimer`. The event loop uses 10 ms ticks.
- `TickTimer::asyncWait`, `asyncWaitAt`, and `RemoteSession::remoteCall` use `asio::async_initiate` with completion tokens. Keep each timer or session alive through its single pending operation. Cancellation and destruction can invoke the handler inline. Mark completion and detach the owner before invoking user code so reentry and late envelopes cannot complete the same operation twice.
- `AsyncActorShell::dispose` detaches and destroys outstanding operations. Use RAII for cleanup because a suspended coroutine may never resume or receive `kShellShutdown`. The shell dispatches remaining queued envelopes through `kDispose` before firing `kInactive`. Inactive handlers cannot rely on submitting more work to that shell.

## Runtime Startup

- `ApplicationLauncher::run` parses flags, registers the built-in handlers in `PipelineHandlerFactory`, and registers `ConfigManager` before invoking the application's module-registration callback. The default configuration path is `config/server.yaml`. The `--config` flag overrides the YAML path. The gateway reads `config/server.crt` and `config/server.key` relative to the working directory.
- `GameWorldEngine` starts modules in registration order and calls their termination hooks in reverse order. Register module dependencies before their consumers. An application using `client.inbound.login` must register a concrete `LoginAuth` under the `LoginAuth` module name.
- `server.network.threads` controls the gateway's Asio I/O threads. `server.worker.threads` controls the event-loop workers. Keep the two settings distinct when changing scheduling or shutdown.
- In the registration callback, use `PlayerManager::registerPlayer<T>()` and `ServiceManager::registerService<T>(path)`. Match `core.<name>` to a `service.core` entry for startup. For a service registered as `extend.<name>`, call `launchService(name)` to load `service.extend.<name>` on demand.
- For dynamic loading, check directories relative to the executable. `PlayerManager` looks in `player/` for `CreatePlayer` and `DestroyPlayer`. `ServiceManager` scans `core/` and `extend/` for `CreateInstance` and `DestroyInstance`. Explicitly registered creators take precedence.

## Pipelines and Message Flow

- Trace handler names from `ApplicationLauncher` through `PipelineHandlerFactory` to the ordered lists in `config/server.yaml`. `Gateway`, `PlayerManager`, and `ServiceManager` skip missing or incompatible handlers. Check installation in each affected pipeline.
- `PackageCodec` decodes client traffic. `ClientLoginHandler` delegates login and logout to `LoginAuth`. For an authenticated player, `ClientCommonInboundHandler` wraps a business packet in an `Envelope` and queues it on the `PlayerShell`. `AbstractActorShell::handleExecutable` dispatches queued envelopes through the shell pipeline.
- Keep built-in Actor inbound handlers focused on execution and async operations. `actor.inbound.runnable` (`ActorRunnableInboundHandler`) runs `kRunnable` during both `kReceived` and `kDispose`. `actor.inbound.async` (`ActorAsyncInboundHandler`) handles `kTimeout` and `kResponse`.
- Runtime Shell inbound handlers manage player reconnection and route packets, periodic ticks, and RPC requests. `player.inbound.package` (`PlayerPackageInboundHandler`) and `service.inbound.package` (`ServicePackageInboundHandler`) dispatch `kPackage`, `kRepeated`, and `kRequest` to `onPackage`, `onTick`, and `onRequest` respectively.
- Both package handlers check for the presence of `kPlayerLoadCompleted` or `kServiceLoadCompleted` on the owning shell. Applications set the key when ready. Setting it to `false` still satisfies `hasAttr`. Without the key, the handler forwards the envelope immediately without buffering it.
- `player.inbound.rebind` (`PlayerRebindInboundHandler`) consumes only `kRebind`. A null channel starts or restarts a 500-tick disconnect timer. Rebinding a channel cancels it. Place application rebind observers before this handler and forward with `ctx->fireChannelRebind(ch)`.
- Applications supply Shell lifecycle handlers, decide when to call `onInitial`, `onStart`, and `onTerminate`, and own database loads, saves, and custom async operations. Delegate Shell exceptions and `std::error_code` events to application handlers subscribing to `kException` and `kErrorCode`. Keep channel error handling and synchronous routing errors separate.
- Forward unconsumed envelopes with `ctx->fireEnvelope(std::move(evl))` for `kReceived` and `ctx->fireDispose(std::move(evl))` for `kDispose`. Each call continues at the next subscriber to that event. Consume handled envelopes only once.
- For `Envelope::fromAsyncResult` (`kAsyncResult`), the application registers a concrete `AsyncResultInboundAdapter` implementing `handleAsyncResult` and adds its name to the relevant YAML list. Return `ReturnCode::kRelease` to free the operation and ID or `ReturnCode::kDiscard` to reserve the ID for a late envelope.

## Runtime Modules and Request Routing

- Runtime wiring guarantees that each required `ServerModule` is registered. Use the result of `GET_MODULE` directly. A missing module is a configuration or programming error and should surface at the point of use. Player and service lookups by target ID can legitimately fail and return the sender's `kRemoteTargetNotFound`.
- `PlayerCommonOutboundHandler::sendRequest` targets services. `ServiceCommonOutboundHandler::sendRequest` targets players or other services in the same world. Route replies to the request's `Envelope::source` and carry the session ID in `Envelope::extend` through both directions.
- Outbound `sendRequest` returns the originating layer's error code for a synchronous routing failure. Forwarding handlers propagate that code. Once the destination is found, call `pushEnvelope` and return `{}`. Both `pushEnvelope` and `execute` return void, so success records the handoff attempt. Delivery and a response can still be lost during shutdown.
- On synchronous send failure, `RemoteSession` cancels with the original error, releases the operation and ID, and skips the timeout. Cancellation can resume the caller inline. Avoid accessing the session afterward.
- For a successfully submitted request, `ActorAsyncInboundHandler` calls `discardAsyncOperate` on the first response or timeout. The other envelope triggers `recycleOperateID`. Reusing the ID early could route a late envelope to a new request. A timer wait has only one timeout envelope and calls `releaseAsyncOperate` on consumption.

## Build, Test, and Development Commands

Use CMake 4.3 or newer and a C++23-capable compiler. Install mimalloc, standalone Asio, spdlog, OpenSSL, Abseil, and yaml-cpp. GoogleTest is required when `BUILD_TESTING` is enabled (the CTest default). The root CMake file supplies platform-specific dependency prefixes. Pass `-DCMAKE_PREFIX_PATH="/path/to/dependencies"` for additional locations.

```sh
cmake -S . -B .build_debug -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build .build_debug --config Debug --parallel
cmake -E copy_directory config .build_debug/tests/runtime/config
ctest --test-dir .build_debug -C Debug --output-on-failure
```

For a focused build, use `cmake --build .build_debug --config Debug --target actor --parallel` and substitute `runtime`, `eventloop_tests`, or `runtime_tests` as needed. Use `-DBUILD_TESTING=OFF` for a libraries-only build. Reconfigure after adding or removing library source files because the module CMake files collect them with globs. Library binaries go to `output/` and archives and import libraries to `output/lib/`, with configuration subdirectories for multi-config generators.

## Coding Style & Naming Conventions

Follow neighboring code with four-space indentation, opening braces on the same line, and `#pragma once` in headers. Use PascalCase for classes and their matching `.h`/`.cpp` filenames, trailing underscores for data members, and the existing `uranus::<module>` namespaces. Preserve local function naming conventions, including Asio-style names such as `get_executor`. Keep template implementations in headers or `.inl` files. CMake generates the `*.export.h` headers.

Keep straightforward logic local. Add or extract a helper without separate approval when it removes duplication, clarifies ownership, or isolates a testable behavior. Use the narrowest practical scope and keep implementation details out of the public API.

## Testing Guidelines

- Match validation to the change. For documentation edits, check referenced paths, symbols, and commands against the checkout and run `git diff --check`. For code changes, build the affected targets and run relevant tests. Expand coverage when shared headers or module boundaries change.
- `eventloop_tests` in `tests/eventloop/` covers executor registration and runnable delivery. The interactive Ctrl+C test is disabled by default.
- `runtime_tests` in `tests/runtime/` registers `RuntimeTest.DemoGameWorld`, a startup and shutdown smoke test. Run it with the sample YAML and TLS files under `config/` in its working directory. CTest uses the build tree's `tests/runtime/` directory. The sample gateway is configured to listen on port 9000. On Windows, the test's post-build copy uses `${THIRD_LIBRARY_DIR}/mimalloc/bin/mimalloc-redirect.dll`.
- Actor has no dedicated test target. The runtime smoke test registers demo types and starts the gateway without a `LoginAuth` implementation or client traffic. For async changes, report which paths were exercised directly, including inline execution, queued execution from another shell or thread, explicit cancellation, and shell disposal. For remote calls, check synchronous failure and both response/timeout orders.

## Commit & Pull Request Guidelines

Use short, imperative commit subjects that describe the change, such as `Preserve request IDs until late responses arrive`. Pull requests should describe the behavior change, affected modules, and build or validation results. Link related issues when available and identify dependency or public API changes explicitly.
