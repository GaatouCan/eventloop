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

    class EVENTLOOP_API SignalWatcher final {

        friend bool detail::StorePendingSignal(PendingSignal pending) noexcept;

        SignalWatcher();
        ~SignalWatcher();

    public:
        DISABLE_COPY_MOVE(SignalWatcher);

        static SignalWatcher *Instance();

        // 进程级选择性接管系统信号；入参为平台原生码（Windows CTRL_*_EVENT / POSIX SIG*）。
        // 仅集合内的信号被接管，集合外保持 OS 默认处置；不支持的码告警并跳过。
        // 约定启动时调用一次，仅首次生效（再次调用被 call_once 静默忽略）。
        // 注意：本阶段已监听信号仍会经 timer 轮询触发 ShutdownGracefully，
        // 勿注册不应导致停机的信号（如仅为屏蔽 SIGPIPE 而注册会让断管直接停服）；回调分发接入后再调整。
        void ListenSignal(const std::set<int> &signals, BaseEventLoop *loop, absl::AnyInvocable<void()> &handler);

        // 读取粘滞信号，不清除；timer 线程每 tick 调用。
        [[nodiscard]] PendingSignal GetCurrentSignal() const;

    private:
        std::atomic<PendingSignal> signal_;
        // 已监听信号的枚举位图（bit = 1u << static_cast<int>(PendingSignal)）；安装前写入、handler 上下文只读。
        std::atomic<uint32_t> listening_;
        std::once_flag install_once_;
    };
}
