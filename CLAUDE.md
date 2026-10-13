# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

C++23 game-server framework (namespace `uranus`, CMake project name `scheduler`). It builds as a set of shared libraries; there is no executable target and no test suite in this repo. Player logic and services are loaded at runtime from separately built shared libraries (see "Runtime" below).

## Build

Requires CMake ≥ 4.3 and Ninja. Third-party packages (mimalloc, spdlog, abseil, asio, yaml-cpp) are found through a hardcoded per-platform prefix in the root `CMakeLists.txt` (`D:/library/install` on Windows, `~/Documents/library/install` on macOS, `~/文档/library/install` on Linux). OpenSSL must be discoverable by `find_package`.

```sh
cmake -S . -B .build_debug -G Ninja -DCMAKE_BUILD_TYPE=Debug   # configure
cmake --build .build_debug                                      # build everything
cmake --build .build_debug --target network                     # build one library (common, recycler, eventloop, network, actor, runtime)
```

- Binaries go to `output/` (DLLs/dylibs) and `output/lib/` (import libs), not the build dir.
- Every module collects sources with `file(GLOB_RECURSE ...)`, so **re-run the configure step after adding or removing files**.
- `<module>/include/<module>/<module>.export.h` (`ACTOR_API`, `NETWORK_API`, etc.) is generated into the source tree by `generate_export_header` at configure time and is gitignored. A fresh checkout won't resolve these headers until you configure.
- The existing `.build_debug` was configured with MSVC on Windows. On macOS with AppleClang, `eventloop` and `network` add `-fexperimental-library`. `Envelope.h` falls back from `std::move_only_function` to `std::function` on Apple.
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

Class hierarchies follow a consistent pattern: a pure interface (`Pipeline`, `Executor`, `Channel`, `GameWorld`), then `Abstract*`, then `Default*`/`Base*` implementations. Virtual inheritance is used heavily. Header-template code lives in `.h`, or in `internal/*.inl` files included at the bottom of the header. `DISABLE_COPY_MOVE(cls)` from `common/noncopy.h` is used throughout.

## Core abstractions

**Pipeline (`pipeline-src`)**: a Netty-style handler chain reused by both the network and actor layers. Handlers report `GetInboundMask()`/`GetOutboundMask()` bitmasks. Inbound events walk forward from the head to the next handler whose inbound mask matches. Outbound events walk backward to the previous handler whose outbound mask matches. `DefaultFixedPipeline` stores contexts in a vector, and **the pipeline takes ownership of handlers passed as raw pointers** (`PushBack(new Handler())`).

**Event loop (`eventloop-src`)**: `DefaultEventLoop<T>` is a two-level scheduler. Its primary queue holds *executors*, and each `DefaultExecutor<T>` owns a secondary `ConcurrentQueue<T>` of tasks. A worker claims one executor at a time and processes a batch, so **work on a single executor is serialized** (this is what makes actors single-threaded). Worker batch sizes are weighted 1/2/4 (`CalculateWorkerWeight`). Lifecycle: create with `loop->BuildExecutor<LoopType, ExecType>()`, then configure, then call `Start()`. `Execute()` before `Start()` buffers work. The lock ordering and the `kInitialed/kRunning/kDirty/kTerminated` state flags are documented in the header comments of `DefaultEventLoop.h` and `DefaultExecutor.h`. Read those before changing scheduling code.

**Network (`network-src`)**: `ServerBootstrap` owns the asio `io_context`, thread pool, acceptor, and SSL context. `AcceptChannel<ChannelT>(setupFn, args...)` constructs a channel per socket and lets `setupFn` install handlers. `AbstractChannel<T>` performs the TLS handshake, fires `ChannelActive`, then runs `ReadLoop() && WriteLoop()` as coroutines. Writes are queued through an asio `concurrent_channel`. Inbound `ChannelRead` and outbound `Write` are `asio::awaitable<void>`. `MessageCodec<T>` (implement `Decode`/`Encode`) is the framing handler. Messages derive from `network::Message`, and `MessageTraits<T>::Wrapper` selects the smart-pointer type.

**Actor (`actor-src`)**:
- `GameWorld` is an `EventLoop<Envelope>` plus a registry of named `ServerModule`s.
- `AbstractActorShell<Actor, Handler>` is simultaneously a `DefaultExecutor<Envelope>`, an `ActorContext`, and an attribute map. It owns one `BaseActor` (`BasePlayer` or `BaseService`) and an `ActorShellPipeline`. Each dequeued `Envelope` goes to `pipeline_->FireEnvelope`.
- Concrete shells are `PlayerShell` (bound weakly to a `PlayerChannel`, supports rebinding on reconnect) and `ServiceShell`. Each has its own handler/pipeline/invoker family under `player/` and `service/`.
- `Envelope` carries either a `PackageUnique` or an `ActorTask` closure.
- `Package` is the wire message. It is pooled via `DECLARE_RECYCLER_GET`/`IMPLEMENT_RECYCLER_GET` (`Package::GetUnique()` acquires from the pool, and the deleter recycles). Do not `new`/`delete` it.
- `PackageCodec` is its length-prefixed codec.

## Runtime (`runtime-src`)

`GameWorldEngine` is the concrete `DefaultGameWorld`. Modules declare `GAMEWORLD_MODULE(ClassName)` in the class body, and the class name becomes the module key. Register a module with `world->RegisterModuleT<T>()` and fetch it with `GET_MODULE(world_or_channel, ClassName)`. `Run`/`Start` call every module's `OnStart()` before starting the workers. Modules live in an `absl::flat_hash_map`, so **module start order is not deterministic**.

- **ConfigManager**: loads `config/server.yaml` (relative to the working directory) and asserts the presence of `server.{server_id, network.port/threads, worker.threads, service.core}`. It also loads registered `LogicConfig`s.
- **Gateway**: a `ServerBootstrap` that installs `PackageCodec` on each `PlayerChannel`. It reads TLS files from `config/server.crt` and `config/server.key`. The port (8080) and thread count are currently hardcoded (`FIXME`).
- **PlayerManager**: unless `RegisterPlayerT<T>()` was called, it loads `<exe dir>/player/player.<dll|so|dylib>`, which must export `CreatePlayer`/`DestroyPlayer`. It maps `PlayerID` to `PlayerShell`.
- **ServiceManager**: service paths are `core.<name>` or `extend.<name>`. On start it scans `<exe dir>/core/` and `<exe dir>/extend/` for shared libraries. Only extend services can be terminated at runtime.
- `ClientLoginHandler` and `LoginProtocol` (message IDs 1001–1010) are a partially implemented login flow with several `TODO`s.

Fatal setup and config errors call `exit(-1)` directly rather than throwing. Logging uses spdlog's `SPDLOG_*` macros.
