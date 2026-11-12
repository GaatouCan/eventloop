#pragma once

#include "AbstractExecutor.h"

#include <cstddef>
#include <common/ConcurrentQueue.h>

namespace uranus::eventloop {

    namespace detail {
        enum class DefaultExecutorFlag: unsigned {
            /** Start committed registry ownership; retained even after removal. */
            kInitialed  = 1u << 0,
            /** A worker owns dispatch or disposal; remains set after disposal is claimed. */
            kRunning    = 1u << 1,
            /** Records task publication for Start/worker scheduling; does not count queued tasks. */
            kDirty      = 1u << 2,
            /** Permanent shutdown request, including when it precedes Start. */
            kTerminated = 1u << 3,
        };
    }

    using moodycamel::ConcurrentQueue;

    template<class E>
    class DefaultEventLoop;

    /**
     * Executor implementation backed by a concurrent secondary task queue.
     *
     * Producers publish activity, while the owning DefaultEventLoop
     * controls the primary executor queue. The creator retains shared ownership
     * through configuration and Start; consumers then retain weak_ptr bindings
     * and promote them only immediately before submitting work.
     */
    template<class Ex>
    class alignas(std::hardware_destructive_interference_size)
    DefaultExecutor : public AbstractExecutor<Ex> {

        template<class E>
        friend class DefaultEventLoop;

        template<ExecutorType E>
        friend class AbstractEventLoop;

    public:
        using ExecutableType = kClearType<Ex>;
        using EventLoopType = EventLoop<ExecutableType>;
        using TimeoutCallback = Executor<Ex>::TimeoutCallback;

        DefaultExecutor() = delete;

        explicit DefaultExecutor(EventLoopType *loop);
        ~DefaultExecutor() override;

        /**
         * Publishes completed configuration, registers once and schedules buffered work.
         * Prior executor shutdown or loop shutdown prevents registration.
         */
        void Start() override;

        /**
         * Sets kTerminated without waiting for worker cleanup. Before Start, only marks
         * the executor as abandoned; no primary-queue entry or Dispose call is requested.
         */
        void Shutdown() override;

        /** Returns whether this executor has started and both it and its event loop are running. */
        [[nodiscard]] bool IsRunning() const override;

        [[nodiscard]] bool IsTerminated() const override;

        [[nodiscard]] bool RunInThread() const override;

        /**
         * Buffers work before Start unless terminated, setting Dirty without entering the primary queue.
         * After Start, accepts work while both executor and loop are running. The caller retains
         * a strong executor reference throughout the submission.
         */
        void Execute(ExecutableType &&elem) override;

        void ExpiresAfter(int64_t tick, int64_t id) override;
        void ExpiresAt(int64_t tick, int64_t id) override;

        uint32_t GetCurrentTick() const override;

    protected:
        [[nodiscard]] DefaultEventLoop<Ex> *GetDefaultEventLoop() const;

        void OnTimeout(TimeoutCallback &&func) override;

        /**
         * Processes at most kMaxBatchSize tasks, with positive weight as the batch-size divisor.
         * Returns false for a full batch; true permits idling only if no publication requires requeueing.
         */
        bool Process(int weight) override;

        /**
         * Drains queued work through DisposeExecutable after unregistration, outside loop locks.
         * Retains Running/Terminated to prevent rescheduling; does not wait for in-flight producers.
         */
        void Dispose() override;

        /** Cleanup hook for each task dequeued by Dispose; the default implementation is empty. */
        virtual void DisposeExecutable(ExecutableType &&elem);

    private:

        static constexpr std::size_t kMaxBatchSize = 64;

        /** Primary-queue membership, cleared on worker claim; every access uses EventLoopType::mtx_. */
        bool queued_ = false;

        /**
         * Combines lifecycle flags and the task-publication handoff for producers, Start and workers.
         * Initialed and Terminated are never cleared; worker claim/release clears Dirty.
         */
        atomic<unsigned> state_;
        /** Secondary task storage, including work buffered before Start. */
        ConcurrentQueue<ExecutableType> queue_;

        /** Reused by Process and Dispose; the scheduler serializes their use even when the worker thread changes. */
        moodycamel::ConsumerToken consumer_token_;

        TimeoutCallback timeout_cb_;
    };
}
