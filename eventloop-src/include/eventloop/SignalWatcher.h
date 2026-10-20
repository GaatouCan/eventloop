#pragma once

#include "eventloop.export.h"

#include <atomic>
#include <common/noncopy.h>
#include <mutex>

namespace uranus::eventloop {

    enum class PendingSignal : int {
        kNone = 0,
        kInterrupt,   // SIGINT / CTRL_C_EVENT / CTRL_BREAK_EVENT
        kTerminate,   // SIGTERM / CTRL_CLOSE / CTRL_LOGOFF / CTRL_SHUTDOWN
        kHangup,      // SIGHUP（仅 POSIX）
    };

    namespace detail {
        // 平台回调（console handler / sigaction）映射后写入单例状态。
        void StorePendingSignal(PendingSignal pending) noexcept;
    }

    class EVENTLOOP_API SignalWatcher final {

        friend void detail::StorePendingSignal(PendingSignal pending) noexcept;

        SignalWatcher();
        ~SignalWatcher();

    public:
        DISABLE_COPY_MOVE(SignalWatcher);

        static SignalWatcher *Instance();

        // 进程级安装，std::call_once 保证只安装一次；可重复调用。
        void InstallSignalHandler();

        // 读取粘滞信号，不清除；timer 线程每 tick 调用。
        [[nodiscard]] PendingSignal GetCurrentSignal() const;

    private:
        std::atomic<PendingSignal> signal_;
        std::once_flag install_once_;
    };
}
