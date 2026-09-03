#pragma once

#include "eventloop/Executor.h"

#include <memory>
#include <atomic>


namespace uranus::actor {

    using std::atomic;
    using std::shared_ptr;
    using std::make_shared;
    using std::enable_shared_from_this;

    class AbstractEventLoop;


    class EVENTLOOP_API AbstractExecutor : public Executor, public enable_shared_from_this<AbstractExecutor> {

    public:
        AbstractExecutor() = delete;

        AbstractExecutor(AbstractEventLoop *loop, const ExecutorID &id);
        ~AbstractExecutor() override;

        [[nodiscard]] EventLoop *GetEventLoop() const override;
        [[nodiscard]] ExecutorID GetExecutorID() const override;

    private:
        AbstractEventLoop *const loop_;
        const ExecutorID id_;
    };
}
