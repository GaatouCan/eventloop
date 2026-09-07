#pragma once

#include "AbstractExecutor.h"

#include <common/internal/ConcurrentQueue.h>
#include <functional>


namespace uranus::eventloop {

    namespace detail {
        enum class DefaultExecutorFlag: unsigned {
            kInitialed  = 1u << 0,
            kRunning    = 1u << 1,
            kDirty      = 1u << 2,
            kTerminated = 1u << 3,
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
     * Producers publish activity, while the owning DefaultEventLoop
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

        void Start() override;

        /** Terminates this executor without starting its remaining queued tasks. */
        void Shutdown() override;

        /** Returns whether this executor and its owning event loop accept work. */
        [[nodiscard]] bool IsRunning() const override;

        /** Submits one task and schedules this executor when necessary. */
        void Execute(ExecutableType &&elem);

    protected:
        /** Processes one weighted batch; returns true when the batch was not filled. */
        bool Process(int weight) override;

        /** Executes one concrete task after all shutdown checks pass. */
        virtual void ProcessExecutable(ExecutableType &&elem) = 0;

        virtual void DisposeExecutable(ExecutableType &&elem);

        void Dispose() override;

    private:

        // Primary-queue membership; every access is protected by EventLoopType::mtx_.
        bool queued_ = false;

        // Running, Dirty and Terminated share one atomic ownership handoff. Terminated is never cleared.
        // Running covers execution and disposal, and stays set once disposal has been claimed.
        atomic<unsigned> state_;
        ConcurrentQueue<ExecutableType> queue_;
        // moodycamel::ProducerToken producer_token_;
        moodycamel::ConsumerToken consumer_token_;
    };
}
