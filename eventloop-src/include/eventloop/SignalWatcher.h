#pragma once

#include "eventloop.export.h"

#include <common/noncopy.h>

#include <atomic>
#include <mutex>
#include <set>
#include <absl/functional/any_invocable.h>


namespace uranus::eventloop {

    // 系统信号 1:1 映射：每个枚举值对应唯一 OS 信号/控制台事件，不做语义合并。
    enum class PendingSignal : int {
        kNone = 0,

#if defined(_WIN32) || defined(_WIN64)
        kCtrlC,         // CTRL_C_EVENT
        kCtrlBreak,     // CTRL_BREAK_EVENT
        kCtrlClose,     // CTRL_CLOSE_EVENT
        kCtrlLogoff,    // CTRL_LOGOFF_EVENT
        kCtrlShutdown,  // CTRL_SHUTDOWN_EVENT
#else
        kSigHup,        // SIGHUP
        kSigInt,        // SIGINT
        kSigQuit,       // SIGQUIT
        kSigUsr1,       // SIGUSR1
        kSigUsr2,       // SIGUSR2
        kSigPipe,       // SIGPIPE
        kSigAlrm,       // SIGALRM
        kSigTerm,       // SIGTERM
        kSigChld,       // SIGCHLD
        kSigXcpu,       // SIGXCPU
        kSigXfsz,       // SIGXFSZ
#endif
    };

    namespace detail {
        // 平台回调（console handler / sigaction）映射后写入单例状态。
        // 未监听/不支持的信号不记录并返回 false（Windows 据此返回 FALSE 交还默认处理）。
        bool StorePendingSignal(PendingSignal pending) noexcept;
    }


    class BaseEventLoop;

    /**
     * 进程级系统信号观察器（单例）：让 loop 轮询查询最后收到的系统信号。
     *
     * 约定：
     *  - 服务启动前在同一线程依次调用 Listen（可多次）设定监听信号，再调用 Install，
     *    之后才 run/start 派生线程；不存在并发创建/注册。
     *  - GetCurrentSignal 返回粘滞的最后收到的信号，不清除；
     *    后到的信号覆盖先到的，loop 未及时读取时只见到最后一个。
     *  - 未 Listen 任何信号时 Install 相当于空跑一次，不安装任何 handler。
     */
    class EVENTLOOP_API SignalWatcher final {

        friend bool detail::StorePendingSignal(PendingSignal pending) noexcept;

        SignalWatcher();
        ~SignalWatcher();

    public:
        DISABLE_COPY_MOVE(SignalWatcher);

        static SignalWatcher *Instance();

        // signals 为平台原生码（Windows CTRL_*_EVENT / POSIX SIG*）；可多次调用，须在 Install 之前完成。
        void Listen(const std::set<int> &signals, BaseEventLoop *loop, absl::AnyInvocable<void()> &&handler);

        // 进程级安装；约定在服务启动（Run/Start）之前最后调用一次，仅首次生效。
        void Install();

        // 读取粘滞信号，不清除；timer 线程每 tick 调用。
        [[nodiscard]] PendingSignal GetCurrentSignal() const;

    private:
        std::atomic<PendingSignal> signal_;

        // Listen 置位的已监听信号掩码（位偏移为 PendingSignal 序号，kNone 位 0 恒不置位）；Install 后只读，handler 上下文无锁查询。
        std::atomic<uint32_t> listening_;
        std::once_flag install_once_;
    };
}
