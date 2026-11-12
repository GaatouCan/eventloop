#pragma once

#include "eventloop.export.h"

#include <common/noncopy.h>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <set>
#include <absl/functional/any_invocable.h>


namespace uranus::eventloop {

    // namespace detail {
    //     // 平台回调写入 SIG* 信号值；未监听或越界的信号返回 false。
    //     // Windows 回调记录信号后等待 CleanCurrentSignal，最长 4 秒。
    //     bool StorePendingSignal(int signo) noexcept;
    // }
    //
    //
    // class BaseEventLoop;
    //
    // using absl::AnyInvocable;
    // using ConsolSignalHandler = AnyInvocable<void(BaseEventLoop *)>;
    //
    // /**
    //  * 进程级信号观察器，当前实现暂时屏蔽。
    //  * 服务派生线程前，须在同一线程完成监听配置与处理器安装。
    //  * 最新信号覆盖旧值，查询不会清除，须显式清理归零。
    //  */
    // class EVENTLOOP_API SignalWatcher final {
    //
    //     friend bool detail::StorePendingSignal(int signo) noexcept;
    //
    //     SignalWatcher();
    //     ~SignalWatcher();
    //
    // public:
    //     DISABLE_COPY_MOVE(SignalWatcher);
    //
    //     static SignalWatcher *Instance();
    //
    //     // signals 使用 SIG*，须在 Install 之前完成；值须满足 0 < signal < 32。
    //     // 不筛选平台支持列表，安装时直接调用平台注册接口。
    //     void Listen(const std::set<int> &signals, BaseEventLoop *loop, AnyInvocable<void()> &&handler);
    //     void Listen(const std::set<int> &signals, BaseEventLoop *loop, ConsolSignalHandler &&handler);
    //
    //     // 进程级安装；约定在服务启动（Run/Start）之前最后调用一次，仅首次生效。
    //     void Install();
    //
    //     [[nodiscard]] int GetCurrentSignal() const;
    //
    //     // 清除粘滞信号（置回 0），并唤醒等待清理完成的 Windows 回调；
    //     // 幂等、可在任意线程调用；约定在优雅关停完成后调用。
    //     void CleanCurrentSignal();
    //
    // private:
    //     std::atomic<int> signal_;
    //
    //     // 位偏移直接使用 SIG* 数值，位 0 保留；Install 后只读，handler 上下文无锁查询。
    //     std::atomic<uint32_t> listening_;
    //     std::once_flag install_once_;
    //
    //     std::mutex clean_mtx_;
    //     std::condition_variable clean_cv_;
    // };
}
