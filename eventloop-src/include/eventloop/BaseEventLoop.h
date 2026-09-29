#pragma once

#include "eventloop.export.h"

#include <common/noncopy.h>


namespace uranus::eventloop {

    class EVENTLOOP_API BaseEventLoop {

    public:
        BaseEventLoop();
        virtual ~BaseEventLoop();

        DISABLE_COPY_MOVE(BaseEventLoop)

        virtual void Initial() = 0;

        virtual void BlockingRun(int num) = 0;
        virtual void AsyncRun(int num) = 0;

        virtual void Shutdown() = 0;

        [[nodiscard]] virtual bool IsRunning() const = 0;
    };
}
