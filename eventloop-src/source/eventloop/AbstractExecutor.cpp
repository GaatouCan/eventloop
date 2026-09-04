#include "eventloop/AbstractExecutor.h"

namespace uranus::eventloop {
    AbstractExecutor::AbstractExecutor(EventLoop *loop, const ExecutorID &id)
        : loop_(loop),
          id_(id) {
    }

    AbstractExecutor::~AbstractExecutor() = default;
}
