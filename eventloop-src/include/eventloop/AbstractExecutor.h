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
     * The EventLoop must remain alive for operations that access it. The creator
     * retains a strong executor reference through configuration and Start; later
     * application bindings use weak_ptr and retain the executor during each call.
     */
    class AbstractExecutor : public Executor, public enable_shared_from_this<AbstractExecutor> {

        template<ExecutorType T>
        friend class AbstractEventLoop;

    public:
        AbstractExecutor() = delete;

        /** Binds the loop and assigned ID without registering or starting the executor. */
        AbstractExecutor(EventLoop *loop, const ExecutorID &id);
        ~AbstractExecutor() override;

        /** Returns the non-owning event-loop pointer supplied at construction. */
        [[nodiscard]] EventLoop *GetEventLoop() const override { return loop_; }

        /** Returns the executor's immutable event-loop/index identifier. */
        [[nodiscard]] ExecutorID GetExecutorID() const override { return id_; }

    private:
        /** Non-owning link used for registration and scheduling; executor references do not keep the loop alive. */
        EventLoop *const loop_;
        const ExecutorID id_;
    };
}
