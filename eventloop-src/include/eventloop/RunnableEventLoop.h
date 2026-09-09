#pragma once

#include "DefaultEventLoop.h"

namespace uranus::eventloop {

    class EVENTLOOP_API RunnableEventLoop final : public DefaultEventLoop<Runnable> {

    };
}
