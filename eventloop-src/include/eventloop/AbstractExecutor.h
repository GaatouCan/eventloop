#pragma once

#include "Executor.h"

#include <memory>
#include <atomic>


namespace uranus::eventloop {

    using std::atomic;
    using std::shared_ptr;
    using std::make_shared;
    using std::enable_shared_from_this;

    template<ExecutorType T>
    class AbstractEventLoop;

    /**
     * Base executor carrying a stable identifier and a non-owning loop pointer.
     *
     * The owning EventLoop must outlive active executor operations. Long-lived
     * application bindings should keep weak_ptr<Executor> and promote it only
     * for the duration of one checked operation.
     */
    class AbstractExecutor : public Executor, public enable_shared_from_this<AbstractExecutor> {

        template<ExecutorType T>
        friend class AbstractEventLoop;

    public:
        AbstractExecutor() = delete;

        AbstractExecutor(EventLoop *loop, const ExecutorID &id);
        ~AbstractExecutor() override;

        /** Returns the non-owning event-loop pointer supplied at construction. */
        [[nodiscard]] EventLoop *GetEventLoop() const override { return loop_; }

        /** Returns the executor's immutable event-loop/index identifier. */
        [[nodiscard]] ExecutorID GetExecutorID() const override { return id_; }

    private:
        EventLoop *const loop_;
        const ExecutorID id_;
    };
}
