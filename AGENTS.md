# AGENTS.md

C++23 多模块库集合(CMake 工程名 `scheduler`)。本仓库只有库:无可执行入口、无测试、无 CI,验证手段就是编译通过。

## 构建

- 工具链:CMake ≥ 4.3 + MSVC(cl.exe)+ Ninja。CLion 配置为 Debug profile,生成目录 `.build_debug`。
  - 全量构建:`cmake --build .build_debug`
  - 只编一个 target:`cmake --build .build_debug --target eventloop`
  - 重新配置:`cmake -B .build_debug -G Ninja -DCMAKE_BUILD_TYPE=Debug`
- **新增/删除源文件后必须重新 configure**:各模块用 `file(GLOB_RECURSE)` 收集源码且未开 `CONFIGURE_DEPENDS`,否则新文件不会参与编译。
- 三方依赖前缀路径硬编码在根 `CMakeLists.txt` 的 `THIRD_LIBRARY_DIR`(Windows 为 `D:/library/install`):mimalloc、spdlog、abseil-cpp、asio、YAML_CPP,另有系统 OpenSSL。换机器或平台先改这里。
- 构建产物输出到 `output/`(DLL)与 `output/lib/`(import lib),已被 .gitignore 忽略。
- 平台以 Windows/MSVC 为主;CMake 里的 macOS/Linux 分支存在但非主要验证对象。

## 模块结构

- 每个 `*-src/` 目录 = 一个 CMake target,别名 `uranus::<name>`:
  `common`、`recycler`、`pipeline`(INTERFACE)、`eventloop`、`network`、`actor`、`runtime`。
- 依赖自下而上:`common` → `eventloop` / `recycler` / `pipeline` → `network` → `actor` → `runtime`(最顶层,含 gateway/service/player/login/config 等游戏服逻辑)。
- 目录布局:公开头 `include/<module>/`,实现 `source/<module>/`;模板实现在 `include/<module>/internal/*.inl`,由所属头文件末尾 include(如 `DefaultEventLoop.h` 末尾引 `internal/DefaultExecutor.inl`)。

## 约定与陷阱

- `generate_export_header` 把 `<module>.export.h` 生成进**源码树**(即 `include/<module>/`),且被 .gitignore 忽略(`*.export.h`)。不要提交、不要手改;新公开头第一行 `#include "<module>.export.h"`,公开类/函数加 `<MODULE>_API` 导出宏。
- 命名空间用 `uranus::<module>`;禁止拷贝/移动用 `common/noncopy.h` 的 `DISABLE_COPY_MOVE(clazz)`。
- 注释写中文,标识符用英文。
- `runtime-src/include/runtime/service/SerivceInboundHandler.h` 文件名拼写错误(Serivce)是现存状态,include 必须按此拼写。
- `SignalWatcher` 的启动契约(单线程 Listen → Install → Run/Start;粘滞信号由 `CleanCurrentSignal` 清除,并放行 Windows close/logoff/shutdown 的优雅关停)写在 `eventloop-src/include/eventloop/SignalWatcher.h` 类注释,改动该类前先读。
- 函数设计(强偏好):不要写游离于类之外、只为单个类服务的 helper 函数,收进该类成员函数;避免短函数,尤其调用点不超过 3 处的——宁可函数职责单一但内部实现较长,重复代码只在函数内部重复即可(锁的范围更可控,参考 `DefaultEventLoop::TimerLooping`)。
- 成员变量初始化不写在声明处:非模板类写在 .cpp 构造函数初始化列表(冒号后),模板类写在头文件构造函数初始化列表(冒号后)。纯数据 struct(聚合体,如 `DefaultEventLoop::TimerNode`)不受此限,声明处默认值配合指定初始化器使用是允许的。
