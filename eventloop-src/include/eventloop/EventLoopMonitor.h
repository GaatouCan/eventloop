#pragma once

#include "eventloop.export.h"

#include <thread>
#include <common/Singleton.h>


namespace uranus::eventloop {

    class BaseEventLoop;

    class EVENTLOOP_API EventLoopMonitor : public Singleton<EventLoopMonitor> {

        friend class Singleton;

        EventLoopMonitor();
        ~EventLoopMonitor() override;

    public:
        void Register(BaseEventLoop *loop);

    private:
        std::thread th_;
    };

}
