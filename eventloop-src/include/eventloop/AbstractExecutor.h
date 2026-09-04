#pragma once

#include "eventloop/Executor.h"

#include <memory>
#include <atomic>


namespace uranus::eventloop {

    using std::atomic;
    using std::shared_ptr;
    using std::make_shared;
    using std::enable_shared_from_this;

    class EventLoop;


    class AbstractExecutor : public Executor, public enable_shared_from_this<AbstractExecutor> {

    public:
        AbstractExecutor() = delete;

        AbstractExecutor(EventLoop *loop, const ExecutorID &id);
        ~AbstractExecutor() override;

        [[nodiscard]] EventLoop *GetEventLoop() const override { return loop_; }
        [[nodiscard]] ExecutorID GetExecutorID() const override { return id_; }

    private:
        EventLoop *const loop_;
        const ExecutorID id_;
    };
}
