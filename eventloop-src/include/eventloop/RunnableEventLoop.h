#pragma once

#include "DefaultEventLoop.h"
#include "RunnableExecutor.h"

namespace uranus::eventloop {

    class EVENTLOOP_API RunnableEventLoop final : public DefaultEventLoop<RunnableEventLoop, RunnableExecutor> {
    // protected:
    //     shared_ptr<AbstractExecutor> CreateExecutor(const ExecutorID &id) override;
    };
}
