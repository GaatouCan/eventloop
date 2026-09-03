#include "eventloop/RunnableExecutor.h"
// #include "eventloop/internal/DefaultExecutor.inl"

namespace uranus::actor {
    RunnableExecutor::RunnableExecutor(EventLoop *loop, const ExecutorID &id)
        : DefaultExecutor(loop, id) {
    }

    RunnableExecutor::~RunnableExecutor() = default;

    void RunnableExecutor::HandleElem(MoveOnlyRunnable &&elem) {
        try {
            std::invoke(elem);
        } catch (std::exception &e) {
            // TODO: handle exception
        }
    }
}
