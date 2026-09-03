#pragma once

#include "eventloop/DefaultExecutor.h"

namespace uranus::eventloop {

    class EVENTLOOP_API RunnableExecutor final : public DefaultExecutor<MoveOnlyRunnable> {

    public:
        RunnableExecutor(EventLoop *loop, const ExecutorID &id);
        ~RunnableExecutor() override;

    protected:
        void HandleElem(MoveOnlyRunnable &&elem) override;
    };
}
