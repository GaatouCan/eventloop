#pragma once

#include "DefaultExecutor.h"
#include "eventloop.export.h"

namespace uranus::eventloop {

    class RunnableEventLoop;


    class EVENTLOOP_API RunnableExecutor final : public DefaultExecutor<RunnableExecutor, Runnable, RunnableEventLoop> {

        friend class RunnableEventLoop;

    public:
        using ExecutableType = Runnable;

        RunnableExecutor(RunnableEventLoop *loop, const ExecutorID &id);
        ~RunnableExecutor() override;

    protected:
        void ProcessExecutable(Runnable &&elem) override;
    };
}
