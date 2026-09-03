#include "eventloop/AbstractExecutor.h"
#include "eventloop/AbstractEventLoop.h"

namespace uranus::actor {
    AbstractExecutor::AbstractExecutor(AbstractEventLoop *loop, const ExecutorID &id)
        : loop_(loop),
          id_(id) {
    }

    AbstractExecutor::~AbstractExecutor() = default;

    EventLoop *AbstractExecutor::GetEventLoop() const {
        return loop_;
    }

    ExecutorID AbstractExecutor::GetExecutorID() const {
        return id_;
    }
}
