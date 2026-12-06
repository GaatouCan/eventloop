# Uranus

Uranus 是一个面向游戏服务端的 C++23 异步运行时库。它将网络 I/O、事件循环和 Actor 消息处理组合在一起，提供玩家连接管理、服务生命周期和可配置的处理器流水线。业务应用提供自己的可执行入口、玩家与服务实现，以及登录认证逻辑。

## 模块

| 模块 | 功能 |
| --- | --- |
| [`common`](common-src/) | 属性表、缓冲区、并发队列、ID 分配、对象回收与动态库加载。 |
| [`pipeline`](pipeline-src/) | 头文件库，提供 Handler、Context 以及入站和出站事件遍历。 |
| [`eventloop`](eventloop-src/) | 将 Executor 调度到工作线程，管理任务队列、定时 tick、周期通知和停机信号。 |
| [`network`](network-src/) | 基于 standalone Asio 的 Channel、编解码接口、网络流水线、I/O Context 池和 TLS 支持。 |
| [`actor`](actor-src/) | 定义 `GameWorld`、`Envelope`、数据包及其编解码器、玩家与服务 Shell，以及 Actor 协程。 |
| [`runtime`](runtime-src/) | 组装上述组件，提供应用启动器、YAML 配置、TLS 网关、登录接口和玩家与服务管理器。 |

## 执行模型

- 网关通过 Asio 协程处理连接与网络数据。登录处理器将登录与退出请求交给应用实现的 `LoginAuth`。已登录客户端的业务包由 `ClientCommonInboundHandler` 封装为 `Envelope`，投递给对应的 `PlayerShell`。
- 每个玩家或服务 Shell 都是一个 Executor。单个 Shell 串行消费自己的队列，不同 Shell 可以在事件循环的多个工作线程上并行。运行时出站处理器通过玩家与服务管理器查找同一运行时内的目标并投递消息。
- Actor 可以用 `spawnCoroutine` 启动 `Awaitable`，用 `TickTimer` 等待 tick，用 `RemoteSession` 等待请求响应或超时，并用 `asyncInitiate` 接入回调式操作。跨线程完成的操作会回到所属 Shell 继续执行。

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
- [`runtime_tests`](tests/runtime/) 中的 `RuntimeTest.DemoGameWorld` 演示运行时装配、启动和停机。它使用示例 YAML 和 TLS 证书，默认配置端口为 `9000`。上面的复制命令将这些文件放到 CTest 的运行时测试工作目录。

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
3. 通过 `PlayerManager::registerPlayer<T>()` 注册玩家实现，通过 `ServiceManager::registerService<T>("core.demo")` 注册与 YAML 中 `service.core` 条目匹配的服务。核心服务随世界启动，扩展服务可以在运行时通过 `launchService` 和 `shutdownService` 管理。管理器也支持从可执行文件旁的 `player/`、`core/` 和 `extend/` 目录加载业务动态库。
4. 从包含 `config/` 的工作目录启动应用。默认配置是 [`config/server.yaml`](config/server.yaml)，可以用 `--config=/path/to/server.yaml` 指定其他 YAML。网关仍从工作目录下的 `config/server.crt` 和 `config/server.key` 读取 TLS 文件。

示例配置用 `server.network` 设置监听端口和 I/O 线程数，用 `server.worker.threads` 设置 Actor 工作线程数。客户端、玩家和服务流水线按 YAML 中的 handler 名称和顺序组装。注册回调和核心服务的最小示例见 [RuntimeTest.cpp](tests/runtime/RuntimeTest.cpp)。开发约定见 [AGENTS.md](AGENTS.md)。
