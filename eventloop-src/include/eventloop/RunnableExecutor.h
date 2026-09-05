#pragma once

#include "DefaultExecutor.h"

namespace uranus::eventloop {

    class RunnableEventLoop;


    class EVENTLOOP_API RunnableExecutor final : public DefaultExecutor<Runnable> {

        friend class RunnableEventLoop;

    public:
        RunnableExecutor(RunnableEventLoop *loop, const ExecutorID &id);
        ~RunnableExecutor() override;

    protected:
        void ProcessExecutable(Runnable &&elem) override;
    };
}
