#pragma once

#include "EventLoop.h"

namespace uranus::eventloop {

    using Runnable = function<void()>;

    class EVENTLOOP_API RunnableEventLoop : public virtual EventLoop<Runnable> {

    };
}
