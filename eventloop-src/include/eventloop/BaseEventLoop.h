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

        virtual void Run(int num) = 0;
        virtual void Start(int num) = 0;

        virtual void ShutdownGracefully() = 0;

        [[nodiscard]] virtual bool IsRunning() const = 0;
    };
}
