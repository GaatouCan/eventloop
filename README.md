# Uranus

Uranus 是一个面向游戏服务端的 C++23 异步运行时库。它将网络 I/O、事件循环和 Actor 消息处理组合在一起，提供玩家连接管理、服务生命周期和可配置的处理器流水线。业务应用提供自己的可执行入口、玩家与服务实现，以及登录认证逻辑。

## 模块

| 模块 | 功能 |
| --- | --- |
| [`common`](common-src/) | 属性表、缓冲区、并发队列、ID 分配、对象回收与动态库加载。 |
| [`pipeline`](pipeline-src/) | 头文件库，提供 Handler、Context 以及入站和出站事件遍历。 |
| [`eventloop`](eventloop-src/) | 将 Executor 调度到工作线程，管理任务队列、定时 tick、周期通知和停机信号。 |
| [`network`](network-src/) | 基于 standalone Asio 的 Channel、编解码接口、网络流水线、I/O Context 池和 TLS 支持。 |
| [`actor`](actor-src/) | 定义 `GameWorld`、`Envelope`、`Package` 和 `PackageCodec`，提供玩家与服务 Shell、Asio 执行器适配器、定时器和请求会话。 |
| [`runtime`](runtime-src/) | 组装上述组件，提供应用启动器、YAML 配置、TLS 网关、登录接口和玩家与服务管理器。 |

## 执行模型

网关在 Asio I/O 线程上处理连接与网络数据。`PackageCodec` 解码客户端数据包，`ClientLoginHandler` 将登录与退出请求交给应用实现的 `LoginAuth`。客户端登录后，`ClientCommonInboundHandler` 将业务包封装成 `Envelope`，投递到对应的 `PlayerShell`。

每个 `PlayerShell` 或 `ServiceShell` 都是一个 Executor。单个 Shell 串行消费自己的队列，不同 Shell 可以在多个工作线程上并行。玩家可以向服务发起请求，服务可以向玩家或其他服务发起请求。出站处理器通过管理器查找同一运行时内的目标，接收方通过 `onPackage` 处理普通消息，通过 `onRequest` 处理请求并返回响应。

### Actor 协程与异步操作

玩家和服务可以通过 `get_executor()` 取得所属 Shell 的 Asio 执行器，用 `asio::co_spawn` 启动返回 `asio::awaitable<void>` 的协程。在所属 Shell 内，执行器可以直接执行任务。跨线程、跨 Shell 或要求 `blocking.never` 时，执行器通过 `runInThread` 将任务放入目标 Shell 的队列。

| 操作 | 接口 | 行为 |
| --- | --- | --- |
| 等待定时器 | [`TickTimer`](actor-src/include/actor/async/TickTimer.h) | `asyncWait` 等待指定数量的 tick，`asyncWaitAt` 等到指定的绝对 tick。每个 tick 为 10 毫秒。 |
| 发起请求 | [`RemoteSession::remoteCall`](actor-src/include/actor/async/RemoteSession.h) | 路由失败时立即以原始错误码完成。提交成功后等待响应，超时时间为 3000 个 tick（30 秒）。 |

这些接口通过 `asio::async_initiate` 支持回调和协程。每个定时器或会话同时只能有一个待完成的操作。请在所属 Shell 内发起和取消操作，并保持对象存活至操作完成。取消或析构可能立即触发回调。

### 玩家和服务的入站处理器

在 YAML 的 `player.handler` 和各服务的 `handler` 列表中，按 [ApplicationLauncher](runtime-src/source/runtime/ApplicationLauncher.cpp) 注册的名称安装处理器。流水线按配置顺序查找订阅了当前事件的处理器。

| 模块 | 注册名 | 职责 |
| --- | --- | --- |
| actor | [`actor.inbound.runnable`](actor-src/source/actor/ActorRunnableInboundHandler.cpp) | 在正常收件（`kReceived`）和关停清理（`kDispose`）时执行 `kRunnable`。 |
| actor | [`actor.inbound.async`](actor-src/source/actor/async/ActorAsyncInboundHandler.cpp) | 处理定时器到期、异步操作超时（`kTimeout`）和 RPC 响应（`kResponse`）。 |
| runtime | [`player.inbound.rebind`](runtime-src/source/runtime/player/PlayerRebindInboundHandler.cpp) | 仅处理玩家连接换绑（`kRebind`），管理断线后的重连计时。 |
| runtime | [`player.inbound.package`](runtime-src/source/runtime/player/PlayerPackageInboundHandler.cpp) | 玩家就绪后分发普通包、周期 Tick 和 RPC 请求，向请求方服务回送响应。 |
| runtime | [`service.inbound.package`](runtime-src/source/runtime/service/ServicePackageInboundHandler.cpp) | 服务就绪后分发普通包、周期 Tick 和 RPC 请求，向请求方玩家或服务回送响应。 |

玩家和服务都需要安装 `actor.inbound.runnable` 和 `actor.inbound.async`，再按类型选择对应的包处理器。需要断线重连时，在玩家流水线中加入 `player.inbound.rebind`。

**玩家断线后**，`PlayerRebindInboundHandler::channelRebind` 启动或重置 500 tick（约 5 秒）的定时器。重新绑定连接会取消计时，超时后 `PlayerManager` 移除玩家。该处理器消费换绑事件，不会调用 `onReconnect()`。业务处理器如需观察换绑，请将它放在 `player.inbound.rebind` 之前，并调用 `ctx->fireChannelRebind(ch)` 继续传递事件。

**玩家或服务就绪后**，应用在对应的 Shell 上设置 `kPlayerLoadCompleted` 或 `kServiceLoadCompleted`。两个包处理器都用 `hasAttr` 检查属性是否存在，设置为 `false` 也会通过检查。属性不存在时，处理器将信封转给下一个订阅 `kReceived` 的节点，不会缓存或自动重放。就绪后，处理器将 `kPackage`、`kRepeated` 和 `kRequest` 分别交给 `onPackage`、`onTick` 和 `onRequest`。

### 应用负责的业务逻辑

应用在 `PipelineHandlerFactory` 注册自己的处理器，并将注册名加入对应的 YAML 列表。

- 应用通过 `kInitial`、`kActive` 和 `kInactive` 等事件管理**业务生命周期和数据读写**，决定何时调用 `onInitial`、`onStart` 和 `onTerminate`，以及如何从数据库加载数据和保存存档。Shell 先通过 `kDispose` 分发队列中的剩余信封，再触发 `kInactive`。如需在 `kInactive` 中异步存档，可向独立的存储模块移交数据快照，避免依赖已关停的 Shell 接收完成通知。
- 应用订阅 Shell 的 `kException` 和 `kErrorCode`，分别通过 `caughtException` 和 `handleErrorCode` 处理**异常和错误码**（`std::error_code`）。网络 Channel 的错误处理和 `sendRequest` 同步返回的路由错误各有独立路径。

应用负责发起**自定义异步操作**并处理业务结果。需要把结果送回 Actor 时，可以使用以下流程。

1. 继承 [`AsyncResultInboundAdapter`](actor-src/include/actor/async/AsyncResultInboundAdapter.h) 并实现 `handleAsyncResult`。该处理器可以放在 `player.inbound.package` 或 `service.inbound.package` 之后，两者都会转发 `kAsyncResult`。
2. 在所属 Shell 内调用 [`AsyncActorShell::createAsyncOperate<T>`](actor-src/include/actor/async/AsyncActorShell.h) 注册操作，`T` 需继承 `AsyncOperate`。取得非负操作 ID 后再启动外部操作。
3. 外部操作完成后，用 `Envelope::fromAsyncResult` 封装操作 ID 和结果，再通过 `pushEnvelope` 投递到所属 Shell。处理器根据 ID 找到操作后调用 `handleAsyncResult`。
4. 如果没有后续消息，返回 `ReturnCode::kRelease` 以释放操作和 ID。如果仍有超时消息在途，返回 `ReturnCode::kDiscard` 以释放操作并保留 ID，等超时消息到达后再回收 ID。

## 构建与测试

需要 CMake 4.3 或更新版本、支持 C++23 的编译器，以及 mimalloc、standalone Asio、spdlog、OpenSSL、Abseil 和 yaml-cpp。启用测试时还需要 GoogleTest。

在仓库根目录执行：

```sh
cmake -S . -B .build_debug -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build .build_debug --config Debug --parallel
cmake -E copy_directory config .build_debug/tests/runtime/config
ctest --test-dir .build_debug -C Debug --output-on-failure
```

根 [CMakeLists.txt](CMakeLists.txt) 已设置平台相关的依赖搜索前缀。依赖安装在其他位置时，配置阶段可追加 `-DCMAKE_PREFIX_PATH="/path/to/dependencies"`。Windows 上的 `runtime_tests` 构建步骤还会从 `${THIRD_LIBRARY_DIR}/mimalloc/bin` 复制 `mimalloc-redirect.dll`。只构建库时使用 `-DBUILD_TESTING=OFF`。

库文件输出到 `output/`，归档和导入库输出到 `output/lib/`。多配置生成器会使用对应的配置子目录。

- [`eventloop_tests`](tests/eventloop/) 验证 Executor 注册与查找，以及跨线程提交的 runnable 在工作线程上的执行。交互式 Ctrl+C 测试默认禁用。
- [`runtime_tests`](tests/runtime/) 中的 `RuntimeTest.DemoGameWorld` 演示运行时装配、启动和停机。它使用示例 YAML 和 TLS 证书，默认监听端口为 `9000`。上面的复制命令将这些文件放到 CTest 的运行时测试工作目录。该测试没有注册 `LoginAuth`，也不发起客户端登录或 Actor 请求。

## 接入业务应用

从源码集成时可以使用 `add_subdirectory` 并链接 `uranus::runtime`。也可以先安装库和 CMake 包：

```sh
cmake --install .build_debug --config Debug --prefix /path/to/uranus
```

在应用的 CMake 项目中配置安装前缀和依赖的搜索路径，然后使用：

```cmake
find_package(uranus CONFIG REQUIRED)
target_compile_features(my_server PRIVATE cxx_std_23)
target_link_libraries(my_server PRIVATE uranus::runtime)
```

1. 在应用的 `main` 中调用 [`ApplicationLauncher::run`](runtime-src/include/runtime/ApplicationLauncher.h)。启动器解析命令行、注册内置流水线处理器并加载配置，然后调用应用传入的注册回调。
2. 在回调中按依赖顺序注册所需模块。使用示例客户端流水线时，应用需要注册具体的 [`LoginAuth`](runtime-src/include/runtime/login/LoginAuth.h) 实现，以及 `PlayerManager`、`ServiceManager` 和 `Gateway`。世界引擎按注册顺序启动模块，停机时按相反顺序调用模块的终止钩子。
3. 通过 `PlayerManager::registerPlayer<T>()` 注册玩家实现。示例中的 `ServiceManager::registerService<T>("core.demo")` 对应 YAML 的 `service.core` 列表中名为 `demo` 的服务，随世界启动。扩展服务用 `extend.<name>` 注册，调用 `launchService(name)` 时读取 `service.extend.<name>`，通过 `shutdownService(sid)` 停止。管理器也支持从可执行文件旁的 `player/`、`core/` 和 `extend/` 目录加载业务动态库。
4. 从包含 `config/` 的工作目录启动应用。默认配置是 [`config/server.yaml`](config/server.yaml)，可以用 `--config=/path/to/server.yaml` 指定其他 YAML。网关仍从工作目录下的 `config/server.crt` 和 `config/server.key` 读取 TLS 文件。

示例配置用 `server.network.port` 设置监听端口，用 `server.network.threads` 和 `server.worker.threads` 分别设置网关 I/O 线程数和 Actor 工作线程数。客户端、玩家和服务流水线按 YAML 中的名称和顺序安装处理器，未注册或类型不匹配的处理器会被跳过。内置名称见 [ApplicationLauncher.cpp](runtime-src/source/runtime/ApplicationLauncher.cpp)，注册回调和核心服务示例见 [RuntimeTest.cpp](tests/runtime/RuntimeTest.cpp)。开发约定见 [AGENTS.md](AGENTS.md)。
