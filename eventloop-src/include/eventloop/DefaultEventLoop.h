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
            /** Run has not begun; Start may already have registered executors. */
            kInitial,

            /** Run has begun and registered executors may execute work. */
            kRunning,

            /** Registered executors are closing; callbacks and worker cleanup may still be in progress. */
            kShuttingDown,

            /** All worker loops have returned and Run has joined the spawned threads. */
            kTerminated,
        };

        /** Assigns batch-size divisors 1, 2 and 4 to approximately half, a quarter and the remaining workers. */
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

    using std::jthread;
    using std::mutex;
    using std::condition_variable_any;
    using std::deque;
    using std::vector;
    using std::unique_lock;
    using std::unique_ptr;
    using std::shared_ptr;
    using std::atomic;
    using std::stop_source;
    using std::stop_token;
    using std::optional;
    using std::make_shared;
    
    template<class E>
    class DefaultExecutor;

    template<class Ex>
    class AbstractExecutor;

    /**
     * Two-level event-loop scheduler for a concrete executable type.
     *
     * Only started executors enter the primary queue, which retains them until
     * a worker takes ownership. Each executor owns its secondary task queue.
     * Shutdown coordinates registered executors; objects still awaiting Start
     * remain under their callers' ownership.
     */
    template<class Ex>
    class DefaultEventLoop : public AbstractEventLoop<DefaultExecutor<Ex>> {

        template<class E>
        friend class DefaultExecutor;

    public:
        using ExecutableType = kClearType<Ex>;
        using ExecutorType = DefaultExecutor<ExecutableType>;
        
        DefaultEventLoop();
        ~DefaultEventLoop() override;

        /**
         * Starts num workers once, including the calling thread. The starting call returns
         * after every worker exits and all spawned threads have been joined; later calls return immediately.
         */
        void BlockingRun(int num) override;

        void AsyncRun(int num) override;

        /**
         * Requests shutdown for registered executors and wakes workers, without waiting
         * for callbacks or disposal to finish. Unstarted executors remain unregistered.
         */
        void Shutdown() override;

        /** Returns true in kRunning; worker cleanup may continue after this becomes false. */
        [[nodiscard]] bool IsRunning() const override;

        /** Submits through an arbitrary registered executor; does nothing when the registry is empty. */
        void Execute(ExecutableType &&elem) override;

    protected:
        /**
         * Registers once and publishes kInitialed unless the executor or loop has shut down.
         * Schedules buffered work after releasing exec_mtx_.
         */
        void RegisterExecutor(const shared_ptr<ExecutorType> &exec) override;

    private:
        /**
         * Adds a started executor when it is neither queued nor owned by a worker.
         * Local termination may request a cleanup entry; global shutdown rejects new entries here.
         * Returns whether an entry was added.
         */
        bool EnqueueExecutor(const shared_ptr<ExecutorType> &exec);

        /**
         * Claims executors for batch processing or disposal and requeues unfinished work.
         * Exits when the primary queue is empty during shutdown; other workers may still be active.
         */
        void WorkerLoop(const stop_token& token, int weight);

    private:
        /** Loop lifecycle; Run publishes kTerminated only after all workers have finished. */
        atomic<detail::DefaultEventLoopState> state_;

        /**
         * Protects pending_, executor queued_ flags and worker claims/releases of kRunning.
         * When both loop locks are needed, acquire this before exec_mtx_.
         */
        mutex mtx_;
        /** Wakes workers for primary-queue work or a loop shutdown request. */
        condition_variable_any cv_;
        /** Primary FIFO of strong references, with at most one queued entry per executor. */
        deque<shared_ptr<ExecutorType>> pending_;

        optional<stop_source> stop_source_;

        /** The num - 1 spawned workers; the thread calling Run supplies the remaining worker. */
        vector<jthread> workers_;
    };
}

#include "eventloop/internal/DefaultExecutor.inl"

namespace uranus::eventloop {
    template<class Ex>
    DefaultEventLoop<Ex>::DefaultEventLoop() {
        // static_assert(std::derived_from<ExecutorType, DefaultExecutor<ExecutorType, ExecutableType>>);
    }


    template<class Ex>
    DefaultEventLoop<Ex>::~DefaultEventLoop() {
        using detail::DefaultEventLoopState;

        for (auto &th: workers_) {
            if (th.joinable()) {
                th.join();
            }
        }

        state_.store(DefaultEventLoopState::kTerminated, std::memory_order_release);
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::BlockingRun(const int num) {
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
                workers_.emplace_back([this, weight = weight[idx]](const stop_token &token) {
                    WorkerLoop(token, weight);
                });
            }
        }

        stop_source_ = std::make_optional<stop_source>();
        WorkerLoop(stop_source_->get_token(), weight[num - 1]);
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::AsyncRun(const int num) {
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
        workers_.reserve(num);
        for (int idx = 0; idx < num; idx++) {
            workers_.emplace_back([this, weight = weight[idx]](const stop_token &token) {
                WorkerLoop(token, weight);
            });
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::Shutdown() {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorFlag;

        {
            // Serialize shutdown with primary-queue updates.
            unique_lock lifecycle_lock(mtx_);

            // Workers and started executors stop accepting work when they observe this transition.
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
                for (const auto &val: this->exec_map_ | std::views::values) {
                    const auto exec = std::dynamic_pointer_cast<ExecutorType>(val);
                    if (exec == nullptr)
                        continue;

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
        // cv_.notify_all();
        for (auto &val : workers_) {
            val.request_stop();
        }

        if (stop_source_.has_value()) {
            stop_source_->request_stop();
        }
    }

    template<class Ex>
    bool DefaultEventLoop<Ex>::IsRunning() const {
        return state_.load(std::memory_order_acquire) == detail::DefaultEventLoopState::kRunning;
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::Execute(ExecutableType &&elem) {
        // The registry returns a short-lived strong reference for this submission only.
        auto exec = this->RandomExecutor();
        if (exec != nullptr) {
            exec->Execute(std::move(elem));
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::RegisterExecutor(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorFlag;

        // auto exec = std::dynamic_pointer_cast<ExecutorType>(val);
        // if (exec == nullptr)
        //     throw std::runtime_error("Invalid executor type");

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

    template<class Ex>
    bool DefaultEventLoop<Ex>::EnqueueExecutor(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorFlag;

        // Global shutdown is responsible for scheduling cleanup of registered executors.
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
            // Worker claims/releases use this lock; disposal retains Running to exclude late requeueing.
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

    template<class Ex>
    void DefaultEventLoop<Ex>::WorkerLoop(const stop_token &token, int weight) {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorFlag;

        while (true) {
            shared_ptr<ExecutorType> exec;

            {
                unique_lock lock(mtx_);
                // Shutdown makes the predicate true even when no cleanup node remains.
                cv_.wait(lock, token, [this] {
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

            // Preserve Initialed/Terminated while releasing Running and capturing Dirty/Terminated together.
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
