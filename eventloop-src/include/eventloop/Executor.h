#pragma once

#include "eventloop/eventloop.export.h"
#include "eventloop/ExecutorID.h"


namespace uranus::eventloop {

    class EventLoop;

    class EVENTLOOP_API Executor {

    public:
        Executor();
        virtual ~Executor();

        Executor(const Executor &) = delete;
        Executor &operator=(const Executor &) = delete;

        Executor(Executor &&) noexcept = delete;
        Executor &operator=(Executor &&) noexcept = delete;

        [[nodiscard]] virtual ExecutorID GetExecutorID() const = 0;
        [[nodiscard]] virtual EventLoop *GetEventLoop() const = 0;

        virtual void Shutdown() = 0;

    protected:
        virtual bool Process(int weight) = 0;
    };
}
