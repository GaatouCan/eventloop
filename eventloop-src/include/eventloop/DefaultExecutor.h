#pragma once

#include "AbstractExecutor.h"

#include <common/internal/ConcurrentQueue.h>
#include <functional>


namespace uranus::eventloop {

    namespace detail {
        /** Describes scheduling ownership for a DefaultExecutor. */
        enum class DefaultExecutorState {
            /** No worker owns the executor and it is absent from the primary queue. */
            kIdle,

            /** The executor is present in the event loop's primary queue. */
            kPending,

            /** One worker exclusively owns and processes the executor. */
            kRunning,

            /** Work arrived while the current worker was processing the executor. */
            kDirty,

            /** No queued task may start and the executor is awaiting removal. */
            kTerminated,
        };
    }

    using std::move_only_function;
    using std::function;
    using moodycamel::ConcurrentQueue;
    using MoveOnlyRunnable = move_only_function<void()>;
    using Runnable = function<void()>;

    template<class T>
    class DefaultEventLoop;

    /**
     * Executor implementation backed by a concurrent secondary task queue.
     *
     * Producers update the scheduling state, while the owning DefaultEventLoop
     * controls the primary executor queue. Consumers should retain weak_ptr
     * bindings and promote them only immediately before submitting work.
     */
    template<class T>
    class DefaultExecutor : public AbstractExecutor {

        template<class U>
        friend class DefaultEventLoop;

    public:
        using ExecutableType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;
        using EventLoopType = DefaultEventLoop<ExecutableType>;

        DefaultExecutor() = delete;

        DefaultExecutor(EventLoopType *loop, const ExecutorID &id);
        ~DefaultExecutor() override;

        /** Submits one task and schedules this executor when necessary. */
        void Execute(ExecutableType &&elem);

        /** Installs a callback invoked when the executor object is destroyed. */
        void Dispose(const Runnable &func);

        /** Terminates this executor without starting its remaining queued tasks. */
        void Shutdown() override;

        /** Returns whether this executor and its owning event loop accept work. */
        [[nodiscard]] bool IsRunning() const override;

    protected:
        /** Processes one weighted batch from the secondary task queue. */
        bool Process(int weight) override;

        /** Executes one concrete task after all shutdown checks pass. */
        virtual void OnExecute(ExecutableType &&elem) = 0;

    private:
        atomic<detail::DefaultExecutorState> state_;
        ConcurrentQueue<ExecutableType> queue_;

        Runnable close_cb_;
    };

    template<class T>
    DefaultExecutor<T>::DefaultExecutor(EventLoopType *loop, const ExecutorID &id)
        : AbstractExecutor(loop, id) {

    }

    template<class T>
    DefaultExecutor<T>::~DefaultExecutor() {
        if (close_cb_) {
            std::invoke(close_cb_);
        }
    }

    template<class T>
    void DefaultExecutor<T>::Dispose(const Runnable &func) {
        close_cb_ = func;
    }
}
