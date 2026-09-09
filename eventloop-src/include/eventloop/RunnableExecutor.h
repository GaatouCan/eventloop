#pragma once

#include "eventloop.export.h"
#include "DefaultExecutor.h"

namespace uranus::eventloop {

    class EVENTLOOP_API RunnableExecutor final : public DefaultExecutor<RunnableExecutor, Runnable> {

    public:
        using ExecutableType = Runnable;

        RunnableExecutor(EventLoop<Runnable> *loop, const ExecutorID &id);
        ~RunnableExecutor() override;

    protected:
        void ProcessExecutable(Runnable &&elem) override;
    };
}
