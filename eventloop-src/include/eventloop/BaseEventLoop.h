#pragma once

// #include "SignalWatcher.h"

#include "eventloop.export.h"

#include <common/noncopy.h>


namespace uranus::eventloop {

    class EVENTLOOP_API BaseEventLoop {

        friend class SignalWatcher;

    public:
        BaseEventLoop();
        virtual ~BaseEventLoop();

        DISABLE_COPY_MOVE(BaseEventLoop)

        virtual void run(int num) = 0;
        virtual void start(int num) = 0;

        // 只请求停机并安排清理，不等待所有工作线程退出。
        virtual void shutdownGracefully() = 0;

        [[nodiscard]] virtual bool isRunning() const = 0;

    protected:
        // virtual void OnConsoleSignal(const std::set<int> &signals, ConsolSignalHandler &&handler) = 0;
    };
}
