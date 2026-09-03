#include "eventloop/AbstractEventLoop.h"
#include "eventloop/AbstractExecutor.h"

namespace uranus::actor::detail {
    EventLoopIdentFactory::EventLoopIdentFactory() = default;
    EventLoopIdentFactory::~EventLoopIdentFactory() = default;

    bool EventLoopIdentFactory::IsInitial() const noexcept {
        return next_id_.load() != 0;
    }

    void EventLoopIdentFactory::Initial() {
        next_id_.store(1);
    }
}
