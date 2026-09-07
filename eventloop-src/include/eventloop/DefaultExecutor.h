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
     * controls the primary executor queue. The creator retains shared ownership
     * through configuration and Start; consumers then retain weak_ptr bindings
     * and promote them only immediately before submitting work.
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

        /** Registers this executor and schedules buffered work unless shutdown has already won. */
        void Start() override;

        /** Terminates this executor; before Start, abandons it without scheduling disposal. */
        void Shutdown() override;

        /** Returns whether this executor has started and both it and its event loop are running. */
        [[nodiscard]] bool IsRunning() const override;

        /** Buffers a task before Start, or schedules this executor when it has started. */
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

        // Initialed, Running, Dirty and Terminated share one atomic ownership handoff.
        // Initialed and Terminated are never cleared.
        // Running covers execution and disposal, and stays set once disposal has been claimed.
        atomic<unsigned> state_;
        ConcurrentQueue<ExecutableType> queue_;
        // moodycamel::ProducerToken producer_token_;
        moodycamel::ConsumerToken consumer_token_;
    };
}
