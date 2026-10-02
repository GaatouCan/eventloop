#include "eventloop/EventLoopMonitor.h"


namespace uranus::eventloop {
    EventLoopMonitor::EventLoopMonitor() {
    }

    EventLoopMonitor::~EventLoopMonitor() {

    }

    void EventLoopMonitor::Register(BaseEventLoop *loop) {
        loops_.insert(loop);
    }
}
