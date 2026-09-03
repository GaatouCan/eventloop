#pragma once

#include "eventloop/DefaultEventLoop.h"
#include "eventloop/RunnableExecutor.h"

namespace uranus::eventloop {

    class EVENTLOOP_API RunnableEventLoop final : public DefaultEventLoop<RunnableExecutor> {
    protected:
        shared_ptr<RunnableExecutor> CreateExecutor(const ExecutorID &id) override;
    };
}
