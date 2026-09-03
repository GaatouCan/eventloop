#include "eventloop/RunnableEventLoop.h"

namespace uranus::eventloop {
    shared_ptr<RunnableExecutor> RunnableEventLoop::CreateExecutor(const ExecutorID &id) {
        auto res = make_shared<RunnableExecutor>(this, id);
        return res;
    }
}
