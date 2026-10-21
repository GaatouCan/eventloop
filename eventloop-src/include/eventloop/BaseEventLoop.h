#pragma once

#include "SignalWatcher.h"

#include <common/noncopy.h>


namespace uranus::eventloop {

    class EVENTLOOP_API BaseEventLoop {

        friend class SignalWatcher;

    public:
        BaseEventLoop();
        virtual ~BaseEventLoop();

        DISABLE_COPY_MOVE(BaseEventLoop)

        [[nodiscard]] virtual int32_t GetEventLoopID() const noexcept = 0;

        virtual void Run(int num) = 0;
        virtual void Start(int num) = 0;

        virtual void ShutdownGracefully() = 0;

        [[nodiscard]] virtual bool IsRunning() const = 0;

    protected:
        virtual void OnConsoleSignal(const std::set<PendingSignal> &signals, ConsolSignalHandler &&handler) = 0;
    };
}
