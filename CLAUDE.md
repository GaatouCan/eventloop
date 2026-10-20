# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

C++23 game-server framework (namespace `uranus`, CMake project name `scheduler`). It builds as a set of shared libraries; there is no executable target and no test suite in this repo. The intended host executable lives outside this repo: it creates a `GameWorldEngine`, registers the `ServerModule`s, and loads player logic and services from separately built shared libraries (see "Runtime" below).

## Build

Requires CMake ≥ 4.3 and Ninja. Third-party packages (mimalloc, spdlog, abseil, asio, yaml-cpp) are found through a hardcoded per-platform prefix in the root `CMakeLists.txt` (`D:/library/install` on Windows, `~/Documents/library/install` on macOS, `~/文档/library/install` on Linux). OpenSSL must be discoverable by `find_package`.

```sh
cmake -S . -B .build_debug -G Ninja -DCMAKE_BUILD_TYPE=Debug   # configure
cmake --build .build_debug                                      # build everything
cmake --build .build_debug --target network                     # build one library (common, recycler, pipeline, eventloop, network, actor, runtime)
```

- Binaries go to `output/` (DLLs/dylibs) and `output/lib/` (import libs), not the build dir.
- Every module collects sources with `file(GLOB_RECURSE ...)`, so **re-run the configure step after adding or removing files**.
- `<module>/include/<module>/<module>.export.h` (`ACTOR_API`, `NETWORK_API`, etc.) is generated into the source tree by `generate_export_header` at configure time and is gitignored. A fresh checkout won't resolve these headers until you configure.
- The existing `.build_debug` was configured with MSVC on Windows. On macOS with AppleClang, `eventloop` and `network` add `-fexperimental-library`.
- `network` defines `URANUS_SSL` publicly and unconditionally, so `TcpSocket` is always an `asio::ssl::stream` and code under `#ifdef URANUS_SSL` is the live path.

## Module layering

Each `*-src/` directory is one library target (aliased as `uranus::<name>`), with public headers under `include/<name>/` and sources under `source/<name>/`. Dependencies, from bottom to top:

```
common      mimalloc, spdlog, absl; utilities (AttributeMap, IdentAllocator, moodycamel ConcurrentQueue, SharedLibrary, BufferHeap)
recycler    → common; thread-local object pools
pipeline    header-only (INTERFACE); generic handler chain
eventloop   → common; two-level executor scheduler
network     → common, pipeline, asio, OpenSSL; coroutine TCP/TLS channels
actor       → recycler, network, eventloop; actors, GameWorld, Package
runtime     → actor, yaml-cpp; concrete engine + server modules
```

Class hierarchies follow a consistent pattern: a pure interface (`Pipeline`, `Executor`, `Channel`, `GameWorld`), then `Abstract*`, then `Default*`/`Base*` implementations. Virtual inheritance is used heavily. Header-template code lives in `.h`, or in `internal/*.inl` files included at the bottom of the header. `DISABLE_COPY_MOVE(cls)` from `common/noncopy.h` is used throughout. Do not initialize data members in the header (no in-class default member initializers); initialize them in the constructor initializer list with parentheses, e.g. `Ctor() : member_(value) {}` — in-class initialization is considered visually noisy here.

## Core abstractions

**Pipeline (`pipeline-src`)**: a Netty-style handler chain reused by both the network and actor layers. Handlers report `GetInboundMask()`/`GetOutboundMask()` bitmasks. Inbound events walk forward from the head to the next handler whose inbound mask matches; outbound events walk backward. `DefaultFixedPipeline` stores contexts in a vector and **takes ownership of handlers passed as raw pointers** (`PushBack("codec", new PackageCodec())`). Masks are snapshotted when a handler is pushed (the context constructor caches them), so build the pipeline before use and don't change masks afterwards.

**Event loop (`eventloop-src`)**: `DefaultEventLoop<T>` is a two-level scheduler. Its primary queue holds *executors*, and each `DefaultExecutor<T>` owns a secondary `ConcurrentQueue<T>` of tasks. A worker claims one executor at a time and processes a batch, so **work on a single executor is serialized** (this is what makes actors single-threaded). Worker batch sizes are weighted 1/2/4 (`CalculateWorkerWeight`). Lifecycle: create with `loop->BuildExecutor<LoopType, ExecType>()`, configure, then call `Start()` (registers the executor and returns) or `Run()` (registers and blocks, using the caller thread as one of the workers); both are one-shot. `Execute()` before `Start()` buffers work. Timers use a hierarchical timing wheel (256 near slots + 4 levels of 64, 10 ms tick) serviced by a dedicated timer thread. Call `ShutdownGracefully()` before destruction: it wakes idle workers and discards pending work, whereas the destructor only joins threads. The lock ordering and the `kInitialed/kRunning/kDirty/kTerminated` state flags are documented in the header comments of `DefaultEventLoop.h` and `DefaultExecutor.h`; read those before changing scheduling code.

**Network (`network-src`)**: `ServerBootstrap` owns the asio `io_context`, thread pool, acceptor, and SSL context. `AcceptChannel<ChannelT>(setupFn, args...)` constructs a channel per socket and lets `setupFn` install handlers. `AbstractChannel<T>` performs the TLS handshake, fires `ChannelActive`, then runs `ReadLoop() && WriteLoop()` as coroutines. `ReadLoop` just calls `pipeline_->FireChannelRead(nullptr)`; the codec pulls bytes from the socket. Writes are queued through an asio `concurrent_channel` and encoded by `WriteLoop`. Inbound `ChannelRead` and outbound `Write` are `asio::awaitable<void>`. `ServerBootstrap::Run` blocks the caller in `io_context::run()`, while `Start` only spawns the pool and returns. `MessageCodec<T>` (implement `Decode`/`Encode`) is the framing handler. Messages derive from `network::Message`, and `MessageTraits<T>::Wrapper` selects the smart-pointer type.

**Actor (`actor-src`)**:
- `GameWorld` is an `EventLoop<Envelope>` plus a registry of named `ServerModule`s.
- `AbstractActorShell<Actor, Handler>` is simultaneously a `DefaultExecutor<Envelope>`, an `ActorContext`, and an attribute map. It owns one `BaseActor` (`BasePlayer` or `BaseService`) and an `ActorShellPipeline`. `PushEnvelope` calls `Execute()`, and each dequeued `Envelope` goes to `pipeline_->FireEnvelope`.
- Concrete shells are `PlayerShell` (bound weakly to a `PlayerChannel`, supports rebinding on reconnect) and `ServiceShell`. Each has its own handler/pipeline/invoker family under `player/` and `service/`.
- `Envelope` carries a `PackageUnique` plus routing metadata: `type` (`kPackage`/`kRequest`/`kResponse`/`kTimer`), a `flag` bitmask (`EnvelopeFlag`), `source` (player/service ID or timer ID), and `extend` (session ID or timer time). `kRequest`/`kResponse` handling is still `TODO` in the player/service handlers.
- `Package` is the wire message. It is pooled via `DECLARE_RECYCLER_GET`/`IMPLEMENT_RECYCLER_GET` (`Package::GetUnique()` acquires from the pool, and the deleter recycles). Do not `new`/`delete` it.
- `PackageCodec` frames with a big-endian `{int64 id, size_t length}` header and a 1 MiB payload cap; `id` is the protocol/opcode (`LoginProtocol`).

## Runtime (`runtime-src`)

`GameWorldEngine` is the concrete `DefaultGameWorld`. Modules declare `GAMEWORLD_MODULE(ClassName)` in the class body, and the class name becomes the module key. Register a module with `world->RegisterModuleT<T>()` and fetch it with `GET_MODULE(world_or_channel, ClassName)`. `Run`/`Start` call every module's `OnStart()` in registration order before starting the workers; `ShutdownGracefully` calls `OnTerminate()` in reverse order. Both methods still contain `TODO`s. The registry is a `flat_hash_map`, but a separate `ordered_` vector preserves registration order.

There is no host executable in this repo, and `LoginAuth` is abstract with no concrete implementation here; the host must provide a `LoginAuth` subclass and register all modules.

- **ConfigManager**: loads `config/server.yaml` (relative to the working directory), reads `server.server_id`, and asserts `server.{network.port, network.threads, worker.threads, service.core}`. It also loads registered `LogicConfig`s on start.
- **Gateway**: a `ServerBootstrap` that installs `PackageCodec`, `ClientLoginHandler`, `ClientInboundHandler`, and `ClientOutboundHandler` on each `PlayerChannel`. It reads TLS files from `config/server.crt` and `config/server.key` (relative to the working directory). Port (8080) and thread count are hardcoded (`FIXME`). Note that `OnStart()` calls `ServerBootstrap::Run`, which blocks the calling thread in `io_context::run()`; this matters because `GameWorldEngine::Start` invokes all `OnStart`s sequentially before starting the world workers.
- **PlayerManager**: unless `RegisterPlayerT<T>()` was called, it loads `<exe dir>/player/player.<dll|so|dylib>`, which must export `CreatePlayer`/`DestroyPlayer`. It maps `PlayerID` to `PlayerShell`, creating a shell with `BuildExecutor<GameWorld, PlayerShell>()` on first login.
- **ServiceManager**: service paths are `core.<name>` or `extend.<name>`. On start it loads `<exe dir>/core/*` and `<exe dir>/extend/*` (libraries export `CreateInstance`/`DestroyInstance`) and launches the core services listed in `server.service.core`. Only extend services can be terminated at runtime; `LaunchService` prefixes the supplied name with `extend.`.
- **Login flow**: `ClientLoginHandler` intercepts `kLogoutRequest` for authenticated channels; unauthenticated packages go to `LoginAuth::OnLoginRequest`. Message IDs live in `LoginProtocol` (1001–1010); the flow is partially implemented with several `TODO`s. A repeated login swaps the channel in `Gateway`, marks the old channel with `kChannelRepeatedKey`, and `PlayerShell` rebinds; on disconnect `PlayerInboundHandler` starts a 500 ms one-shot timer that removes the player if no reconnect happens.

Inbound message path: `ReadLoop` → `PackageCodec::Decode` → `ClientLoginHandler` → `ClientInboundHandler` wraps the package in an `Envelope` and pushes it to the player's `PlayerShell` executor → `PlayerInboundHandler` → `BasePlayer::OnPackage`. Outbound is the mirror: actor `SendPackage` → shell pipeline → `PlayerChannel::Write` → asio `concurrent_channel` → `WriteLoop` → `PackageCodec::Encode`.

Fatal setup and config errors call `exit(-1)` directly rather than throwing. Logging uses spdlog's `SPDLOG_*` macros.
