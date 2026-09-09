#include "eventloop/EventLoopMonitor.h"
//
// #include "RunnableEventLoop.h"
// #include "RunnableExecutor.h"

namespace uranus::eventloop {
    EventLoopMonitor::EventLoopMonitor() {
    }

    EventLoopMonitor::~EventLoopMonitor() {
        if (th_.joinable()) {
            th_.join();
        }
    }

    void EventLoopMonitor::Register(BaseEventLoop *loop) {
        // TODO:

        // if (auto *temp = dynamic_cast<RunnableEventLoop *>(loop)) {
        //     auto exec = temp->BuildExecutor<RunnableExecutor>();
        // }
    }
}
