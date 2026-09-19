#pragma once

#include "DefaultEventLoop.h"
#include "RunnableEventLoop.h"
#include "RunnableExecutor.h"

namespace uranus::eventloop {

    class EVENTLOOP_API RunnableEventLoopImpl final : public RunnableEventLoop, public DefaultEventLoop<Runnable> {


    };
}
