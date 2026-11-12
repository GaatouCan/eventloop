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
    //  * 进程级系统信号观察器（单例）：让 loop 轮询查询最后收到的系统信号。
    //  *
    //  * 约定：
    //  *  - 服务启动前在同一线程依次调用 Listen（可多次）设定监听信号，再调用 Install，
    //  *    之后才 run/start 派生线程；不存在并发创建/注册。
    //  *  - GetCurrentSignal 返回粘滞的最后收到的信号，后到的信号覆盖先到的，
    //  *    loop 未及时读取时只见到最后一个；由 CleanCurrentSignal 清除（置回 0）。
    //  *  - 未 Listen 任何信号时 Install 相当于空跑一次，不安装任何 handler。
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
    //     // 读取粘滞信号（由 CleanCurrentSignal 清除）；timer 线程每 tick 调用。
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
