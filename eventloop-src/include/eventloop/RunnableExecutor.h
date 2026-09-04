#pragma once

#include "DefaultExecutor.h"

namespace uranus::eventloop {

    class EVENTLOOP_API RunnableExecutor final : public DefaultExecutor<Runnable> {

    public:
        RunnableExecutor(EventLoop *loop, const ExecutorID &id);
        ~RunnableExecutor() override;

    protected:
        void OnExecute(Runnable &&elem) override;
    };
}
