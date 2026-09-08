#pragma once

#include "DefaultEventLoop.h"
#include "RunnableExecutor.h"

namespace uranus::eventloop {

    class EVENTLOOP_API RunnableEventLoop final : public DefaultEventLoop<RunnableExecutor> {
    // protected:
    //     shared_ptr<AbstractExecutor> CreateExecutor(const ExecutorID &id) override;
    };
}
