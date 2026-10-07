#include "eventloop/AbstractEventLoop.h"

namespace uranus::eventloop::detail {
    EventLoopIdentFactory::EventLoopIdentFactory() = default;
    EventLoopIdentFactory::~EventLoopIdentFactory() = default;

    bool EventLoopIdentFactory::IsInitial() const noexcept {
        return next_id_.load(std::memory_order_relaxed) != 0;
    }

    void EventLoopIdentFactory::Initial() {
        next_id_.store(1, std::memory_order_relaxed);
    }
}