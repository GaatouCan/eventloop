#include "eventloop/RunnableExecutor.h"
#include "eventloop/RunnableEventLoop.h"


namespace uranus::eventloop {
    RunnableExecutor::RunnableExecutor(EventLoop<Runnable> *loop, const ExecutorID &id)
        : AbstractExecutor(loop, id),
          DefaultExecutor(loop, id) {
    }

    RunnableExecutor::~RunnableExecutor() = default;

    void RunnableExecutor::ProcessExecutable(Runnable &&elem) {
        try {
            std::invoke(elem);
        } catch (std::exception &e) {
            // TODO: handle exception
        }
    }
}
