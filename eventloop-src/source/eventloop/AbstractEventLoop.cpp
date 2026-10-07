#include "eventloop/AbstractEventLoop.h"

namespace uranus::eventloop::detail {
    EventLoopIdentFactory::EventLoopIdentFactory()
        : IdentFactory(1) {
    }

    EventLoopIdentFactory::~EventLoopIdentFactory() = default;
}
