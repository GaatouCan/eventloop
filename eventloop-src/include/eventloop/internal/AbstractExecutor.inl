#pragma once

namespace uranus::eventloop {
    template<class Ex>
    AbstractExecutor<Ex>::AbstractExecutor(EventLoopType *loop, const ExecutorID &id)
        : loop_(loop),
          id_(id) {
    }

    template<class Ex>
    AbstractExecutor<Ex>::~AbstractExecutor() = default;
}