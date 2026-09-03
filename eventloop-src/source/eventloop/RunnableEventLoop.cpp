#include "eventloop/RunnableEventLoop.h"

namespace uranus::actor {
    shared_ptr<RunnableExecutor> RunnableEventLoop::CreateExecutor(const ExecutorID &id) {
        auto res = make_shared<RunnableExecutor>(this, id);
        return res;
    }
}
