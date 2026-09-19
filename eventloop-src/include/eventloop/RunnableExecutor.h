#pragma once

#include <functional>

#include "eventloop.export.h"
#include "Executor.h"

namespace uranus::eventloop {

    using Runnable = std::function<void()>;

    class EVENTLOOP_API RunnableExecutor : public virtual Executor<Runnable> {

    public:
        RunnableExecutor();
        ~RunnableExecutor() override;
    };
}
