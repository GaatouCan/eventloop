#pragma once

#include "AbstractEventLoop.h"
#include "DefaultExecutor.h"

#include <deque>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <vector>
#include <memory>
#include <atomic>
#include <cassert>


namespace uranus::eventloop {

    namespace detail {
        /** Describes the lifecycle of a DefaultEventLoop. */
        enum class DefaultEventLoopState {
            /** Run has not claimed the event loop yet. */
            kInitial,

            /** Workers are active and the loop accepts new work. */
            kRunning,

            /** Shutdown has stopped submissions and workers are removing executors. */
            kShuttingDown,

            /** Every worker has stopped and the loop no longer accepts work. */
            kTerminated,
        };

        inline std::vector<int> CalculateWorkerWeight(const int num) {
            if (num <= 0) {
                return {};
            }

            const int full_count = (num + 1) / 2;
            const int half_count = (num + 2) / 4;
            const int quarter_count = num - full_count - half_count;

            std::vector<int> result;
            result.reserve(num);
            result.insert(result.end(), full_count, 1);
            result.insert(result.end(), half_count, 2);
            result.insert(result.end(), quarter_count, 4);

            return result;
        }
    }

    using std::thread;
    using std::mutex;
    using std::condition_variable;
    using std::deque;
    using std::vector;
    using std::unique_lock;
    using std::unique_ptr;
    using std::shared_ptr;
    using std::atomic;
    using std::make_shared;

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    /**
     * Two-level event-loop scheduler for a concrete executable type.
     *
     * The primary queue retains schedulable executors until a worker takes ownership.
     * Each executor owns a concurrent secondary task queue; the loop owns registered executors.
     * External components should retain weak_ptr<Executor> bindings.
     */
    template<class T>
    class DefaultEventLoop : public AbstractEventLoop<DefaultExecutor<kClearType<T>>> {

    public:
        using ExecutableType = kClearType<T>;
        using ExecutorType = DefaultExecutor<ExecutableType>;

    private:
        template<class U>
        friend class DefaultExecutor;

    public:
        DefaultEventLoop();
        ~DefaultEventLoop() override;

        /** Starts the worker pool and runs one worker on the calling thread. */
        void Run(int num) override;

        /** Stops submissions, terminates every executor, and wakes all workers. */
        void Shutdown() override;

        /** Returns whether this event loop currently accepts and processes work. */
        [[nodiscard]] bool IsRunning() const override;

        /** Submits work through an arbitrary registered executor. */
        void Execute(ExecutableType &&elem);

    protected:
        void RegisterExecutor(const shared_ptr<ExecutorType> &exec) override;

    private:
        /** Queues an executor only when no primary node or worker already owns it. */
        bool EnqueueExecutor(const shared_ptr<ExecutorType> &exec);

        /** Repeatedly claims pending executors and processes weighted task batches. */
        void WorkerLoop(int weight);

    private:
        atomic<detail::DefaultEventLoopState> state_;

        mutex mtx_;
        condition_variable cv_;

        deque<shared_ptr<ExecutorType>> pending_;

        vector<thread> workers_;
    };
}

#include "eventloop/internal/DefaultExecutor.inl"

namespace uranus::eventloop {
    template<class T>
    DefaultEventLoop<T>::DefaultEventLoop()
        : state_(detail::DefaultEventLoopState::kInitial) {

    }

    template<class T>
    DefaultEventLoop<T>::~DefaultEventLoop() {
        for (auto &th: workers_) {
            if (th.joinable()) {
                th.join();
            }
        }
    }

    template<class T>
    void DefaultEventLoop<T>::Run(int num) {
        using detail::DefaultEventLoopState;

        // Only one caller may claim an event loop that has not been run before.
        if (auto expected = DefaultEventLoopState::kInitial; !state_.compare_exchange_strong(expected,
            DefaultEventLoopState::kRunning,
            std::memory_order_acq_rel,
            std::memory_order_acquire)
        )
            return;

        if (num < 1)
            throw std::runtime_error("Number of workers must be greater than 0.");

        const auto weight = detail::CalculateWorkerWeight(num);

        // Additional workers run in owned threads; the caller is also a worker.
        if (num > 1) {
            workers_.reserve(num - 1);
            for (int idx = 0; idx < num - 1; idx++) {
                workers_.emplace_back([this, weight = weight[idx]] { WorkerLoop(weight); });
            }
        }

        WorkerLoop(weight[num - 1]);

        for (auto &th: workers_) {
            if (th.joinable()) {
                th.join();
            }
        }

        state_.store(DefaultEventLoopState::kTerminated, std::memory_order_release);
    }

    template<class T>
    void DefaultEventLoop<T>::Shutdown() {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorFlag;

        {
            // Serialize shutdown with primary-queue updates.
            unique_lock lifecycle_lock(mtx_);

            // This transition is the shutdown linearization point for submissions.
            if (auto expected = DefaultEventLoopState::kRunning; !state_.compare_exchange_strong(expected,
                DefaultEventLoopState::kShuttingDown,
                std::memory_order_acq_rel,
                std::memory_order_acquire)
            ) {
                assert(expected != DefaultEventLoopState::kInitial);
                return;
            }

            {
                // Registration checks loop shutdown under this lock, so every committed Start is covered.
                unique_lock executor_lock(this->exec_mtx_);
                for (const auto &exec: this->exec_map_ | std::views::values) {
                    // Running workers enqueue themselves for cleanup after their batch.
                    // Executors without a worker or primary node need a cleanup node here.
                    const auto previous = exec->state_.fetch_or((unsigned)DefaultExecutorFlag::kTerminated, std::memory_order_acq_rel);
                    if (!exec->queued_ && !(previous & (unsigned)DefaultExecutorFlag::kRunning)) {
                        pending_.push_back(std::move(exec));
                        pending_.back()->queued_ = true;
                    }
                }
            }
        }

        // Wake both workers waiting for cleanup nodes and workers waiting to exit.
        cv_.notify_all();
    }

    template<class T>
    bool DefaultEventLoop<T>::IsRunning() const {
        return state_.load(std::memory_order_acquire) == detail::DefaultEventLoopState::kRunning;
    }

    template<class T>
    void DefaultEventLoop<T>::Execute(ExecutableType &&elem) {
        // The registry returns a short-lived strong reference for this submission only.
        auto exec = this->RandomExecutor();
        if (exec != nullptr) {
            exec->Execute(std::move(elem));
        }
    }

    template<class T>
    void DefaultEventLoop<T>::RegisterExecutor(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorFlag;

        unsigned previous;
        {
            unique_lock lock(this->exec_mtx_);

            // A shutdown that has scanned the registry must reject later registrations.
            // If shutdown starts after this check, its scan waits for this registration.
            const auto loop_state = state_.load(std::memory_order_acquire);
            if (loop_state == DefaultEventLoopState::kShuttingDown || loop_state == DefaultEventLoopState::kTerminated) {
                return;
            }

            previous = exec->state_.load(std::memory_order_acquire);
            if (previous & ((unsigned)DefaultExecutorFlag::kInitialed | (unsigned)DefaultExecutorFlag::kTerminated)) {
                return;
            }

            const auto [it, inserted] = this->exec_map_.try_emplace(exec->GetExecutorID(), exec);
            if (!inserted) {
                return;
            }

            // Publish Initialed only if Shutdown has not won; preserve every Dirty publication.
            while (!exec->state_.compare_exchange_weak(previous,
                previous | (unsigned)DefaultExecutorFlag::kInitialed,
                std::memory_order_acq_rel,
                std::memory_order_acquire)
            ) {
                if (previous & (unsigned)DefaultExecutorFlag::kTerminated) {
                    // The entry was never published outside this lock. Abandon it without Dispose or ID recycling.
                    this->exec_map_.erase(it);
                    return;
                }
            }
        }

        // Earlier submissions are captured above; later producers observe Initialed and schedule themselves.
        // Release the registry lock before acquiring the primary-queue lock in EnqueueExecutor.
        if (previous & (unsigned)DefaultExecutorFlag::kDirty) {
            this->EnqueueExecutor(exec);
        }
    }

    template<class T>
    bool DefaultEventLoop<T>::EnqueueExecutor(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorFlag;

        // Global shutdown already supplies cleanup ownership for every registered executor.
        const auto state = state_.load(std::memory_order_acquire);
        if (state == DefaultEventLoopState::kShuttingDown || state == DefaultEventLoopState::kTerminated)
            return false;

        if (const auto id = exec->GetExecutorID(); id.loop != this->GetEventLoopID())
            return false;

        {
            // Protect the primary queue and close the gap after the initial state check.
            unique_lock lock(mtx_);

            const auto current = state_.load(std::memory_order_acquire);
            if (current == DefaultEventLoopState::kShuttingDown || current == DefaultEventLoopState::kTerminated) {
                return false;
            }

            // Unstarted executors only buffer tasks; they never acquire a primary-queue reference.
            // A worker may have claimed the executor after the producer published Dirty.
            // Running changes only under this lock, so this check also excludes active disposal.
            const auto exec_state = exec->state_.load(std::memory_order_acquire);
            if (!(exec_state & (unsigned)DefaultExecutorFlag::kInitialed) || exec->queued_ || (exec_state & (unsigned)DefaultExecutorFlag::kRunning)) {
                return false;
            }

            pending_.push_back(exec);
            exec->queued_ = true;
        }

        cv_.notify_one();
        return true;
    }

    template<class T>
    void DefaultEventLoop<T>::WorkerLoop(int weight) {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorFlag;

        while (true) {
            shared_ptr<ExecutorType> exec;

            {
                unique_lock lock(mtx_);
                // Shutdown makes the predicate true even when no cleanup node remains.
                cv_.wait(lock, [this] {
                    return !pending_.empty() || state_.load(std::memory_order_acquire) != DefaultEventLoopState::kRunning;
                });

                if (pending_.empty())
                    break;

                // Transfer primary membership to worker ownership before releasing the lock.
                exec = std::move(pending_.front());
                pending_.pop_front();
                exec->queued_ = false;

                // Claim Running and clear old Dirty publications without overwriting the lifecycle flags.
                auto expected = exec->state_.load(std::memory_order_relaxed);
                while (!exec->state_.compare_exchange_weak(expected,
                    (expected & ~(unsigned)DefaultExecutorFlag::kDirty) | (unsigned)DefaultExecutorFlag::kRunning,
                    std::memory_order_acq_rel,
                    std::memory_order_acquire)
                ) {
                    // Retry using the updated flags supplied by the failed CAS.
                }
            }

            // Before Process starts, stopped executors can be disposed immediately.
            // Running stays set throughout disposal to exclude late requeueing.
            if (!exec->IsRunning()) {
                this->RemoveExecutor(exec);
                continue;
            }

            const bool drained = exec->Process(weight);

            // Preserve Terminated while releasing ownership and capturing Dirty/Terminated together.
            // Earlier submissions/shutdowns are handled here; later callers observe no Running owner.
            unique_lock lock(mtx_);

            const auto previous = exec->state_.fetch_and(~((unsigned)DefaultExecutorFlag::kRunning | (unsigned)DefaultExecutorFlag::kDirty), std::memory_order_acq_rel);
            if (!drained || (previous & ((unsigned)DefaultExecutorFlag::kDirty | (unsigned)DefaultExecutorFlag::kTerminated)) || !IsRunning()) {
                // Give terminated executors one final queue turn before disposal.
                // Publish directly under the lock so global shutdown cannot reject this cleanup node.
                pending_.push_back(std::move(exec));
                pending_.back()->queued_ = true;
                lock.unlock();

                cv_.notify_one();
            }
        }
    }
}
