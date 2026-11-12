#include "eventloop/AbstractEventLoop.h"

namespace uranus::eventloop::detail {
    EventLoopIdentFactory::EventLoopIdentFactory()
        : IdentFactory(1) {
    }

    EventLoopIdentFactory::~EventLoopIdentFactory() = default;

    EventLoopIdentFactory *EventLoopIdentFactory::instance() {
        static auto *inst = new EventLoopIdentFactory();
        return inst;
    }
}
