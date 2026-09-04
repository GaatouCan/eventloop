#pragma once

#include "eventloop/DefaultEventLoop.h"
#include "eventloop/RunnableExecutor.h"

namespace uranus::eventloop {

    class EVENTLOOP_API RunnableEventLoop final : public DefaultEventLoop<RunnableExecutor> {
    protected:
        shared_ptr<AbstractExecutor> CreateExecutor(const ExecutorID &id) override;
    };
}
