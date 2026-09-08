#pragma once

#include "Executor.h"

#include <memory>
#include <atomic>


namespace uranus::eventloop {

    using std::atomic;
    using std::shared_ptr;
    using std::make_shared;
    using std::enable_shared_from_this;

    // template<ExecutorType T>
    // class AbstractEventLoop;

    /**
     * Base executor carrying a stable identifier and a non-owning loop pointer.
     *
     * The EventLoop must remain alive for operations that access it. The creator
     * retains a strong executor reference through configuration and Start; later
     * application bindings use weak_ptr and retain the executor during each call.
     */
    template<class Ex, class LoopType>
    class AbstractExecutor : public Executor<Ex, LoopType>, public enable_shared_from_this<AbstractExecutor<Ex, LoopType>> {

        template<class E, class D>
        friend class AbstractEventLoop;

    public:
        using ExecutableType = std::remove_cvref_t<std::remove_all_extents_t<Ex>>;
        using EventLoopType = std::remove_cvref_t<std::remove_all_extents_t<LoopType>>;

        AbstractExecutor() = delete;

        /** Binds the loop and assigned ID without registering or starting the executor. */
        AbstractExecutor(EventLoopType *loop, const ExecutorID &id);
        ~AbstractExecutor() override;

        /** Returns the non-owning event-loop pointer supplied at construction. */
        [[nodiscard]] EventLoopType *GetEventLoop() const override { return loop_; }

        /** Returns the executor's immutable event-loop/index identifier. */
        [[nodiscard]] ExecutorID GetExecutorID() const override { return id_; }

    private:
        /** Non-owning link used for registration and scheduling; executor references do not keep the loop alive. */
        EventLoopType *const loop_;
        const ExecutorID id_;
    };

    template<class Ex, class LoopType>
    AbstractExecutor<Ex, LoopType>::AbstractExecutor(EventLoopType *loop, const ExecutorID &id)
        : loop_(loop),
          id_(id){
    }

    template<class Ex, class LoopType>
    AbstractExecutor<Ex, LoopType>::~AbstractExecutor() = default;
}
