#pragma once

#include "RunnableExecutor.h"
#include "DefaultEventLoop.h"


namespace uranus::eventloop {

    class EVENTLOOP_API RunnableExecutorImpl final : public RunnableExecutor, public DefaultExecutor<Runnable> {

    public:
        RunnableExecutorImpl(EventLoop<Runnable> *loop, const ExecutorID &id);


    protected:
        void ProcessExecutable(ExecutableType &&elem) override;
    };
}
