#include "eventloop/RunnableExecutor.h"
#include "eventloop/DefaultEventLoop.h"


namespace uranus::eventloop {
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
