#pragma once

#include "AbstractExecutor.h"

#include <common/internal/ConcurrentQueue.h>
#include <functional>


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

    using std::move_only_function;
    using std::function;
    using moodycamel::ConcurrentQueue;
    using MoveOnlyRunnable = move_only_function<void()>;
    using Runnable = function<void()>;

    /**
     * Executor implementation backed by a concurrent secondary task queue.
     *
     * Producers publish activity, while the owning DefaultEventLoop
     * controls the primary executor queue. The creator retains shared ownership
     * through configuration and Start; consumers then retain weak_ptr bindings
     * and promote them only immediately before submitting work.
     */
    template<class Derived, class Ex, class LoopType>
    class DefaultExecutor : public AbstractExecutor<Ex, LoopType> {

        template<class E, class D>
        friend class DefaultEventLoop;

        template<class E, class D>
        friend class AbstractEventLoop;

    public:
        using ExecutableType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<Ex>>>;
        using EventLoopType = LoopType;

        DefaultExecutor() = delete;

        DefaultExecutor(EventLoopType *loop, const ExecutorID &id);
        /** Destroys remaining task objects through queue destruction, without invoking disposal hooks. */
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

        /**
         * Buffers work before Start unless terminated, setting Dirty without entering the primary queue.
         * After Start, accepts work while both executor and loop are running. The caller retains
         * a strong executor reference throughout the submission.
         */
        void Execute(ExecutableType &&elem) override;

    protected:
        /**
         * Processes one batch with positive weight as its size divisor. Returns false for
         * a full batch or observed shutdown; true permits idling only if no publication requires requeueing.
         */
        bool Process(int weight) override;

        /** Worker callback for one task after its shutdown check; invoked without scheduler or registry locks. */
        virtual void ProcessExecutable(ExecutableType &&elem) = 0;

        /** Cleanup hook for each task dequeued by Dispose; the default implementation is empty. */
        virtual void DisposeExecutable(ExecutableType &&elem);

        /**
         * Drains queued work through DisposeExecutable after unregistration, outside loop locks.
         * Retains Running/Terminated to prevent rescheduling; does not wait for in-flight producers.
         */
        void Dispose() override;

    private:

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
    };
}
