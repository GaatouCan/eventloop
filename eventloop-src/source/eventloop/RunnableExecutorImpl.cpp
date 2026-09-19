#include "RunnableExecutorImpl.h"

namespace uranus::eventloop {
    RunnableExecutorImpl::RunnableExecutorImpl(EventLoop<Runnable> *loop, const ExecutorID &id)
        : DefaultExecutor(loop, id){
    }

    void RunnableExecutorImpl::ProcessExecutable(ExecutableType &&elem) {
        try {
            std::invoke(elem);
        } catch (std::exception &e) {
            // TODO: handle exception
        }
    }
}
