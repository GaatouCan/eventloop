#pragma once

#include "eventloop.export.h"
#include "ExecutorID.h"

#include <common/noncopy.h>


namespace uranus::eventloop {

    class EventLoop;

    class EVENTLOOP_API Executor {

    public:
        Executor();
        virtual ~Executor();

        DISABLE_COPY_MOVE(Executor)

        [[nodiscard]] virtual ExecutorID GetExecutorID() const = 0;
        [[nodiscard]] virtual EventLoop *GetEventLoop() const = 0;

        virtual void Shutdown() = 0;

        [[nodiscard]] virtual bool IsRunning() const = 0;

    protected:
        virtual bool Process(int weight) = 0;
    };
}
