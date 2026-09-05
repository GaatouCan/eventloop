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

#include <absl/container/flat_hash_set.h>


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
    using std::weak_ptr;
    using std::atomic;
    using std::make_shared;
    using absl::flat_hash_set;


    /**
     * Two-level event-loop scheduler for a concrete executable type.
     *
     * The primary queue contains schedulable executors and each executor owns a
     * concurrent secondary task queue. The event loop owns registered executors;
     * external components should retain weak_ptr<Executor> bindings.
     */
    template<class T>
    class DefaultEventLoop : public AbstractEventLoop {

    public:
        using ExecutableType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;
        using ExecutorType = DefaultExecutor<ExecutableType>;

    private:
        template<class U>
        friend class DefaultExecutor;

        struct QueueNode final {
            ExecutorID id;
            weak_ptr<ExecutorType> exec;
        };

    public:
        DefaultEventLoop();
        ~DefaultEventLoop() override;

        /** Starts the worker pool and runs one worker on the calling thread. */
        void Run(int num) override;

        /** Stops submissions, terminates every executor, and wakes all workers. */
        void Shutdown() override;

        /** Returns whether this event loop currently accepts and processes work. */
        [[nodiscard]] bool IsRunning() const override;

        /** Builds an executor while excluding concurrent loop-wide shutdown. */
        shared_ptr<Executor> BuildExecutor() override;

        /** Submits work through an arbitrary registered executor. */
        void Execute(ExecutableType &&elem);

    protected:
        /** Publishes the final terminated state after all workers have stopped. */
        void CleanUp() override;

    private:
        /** Adds an executor to the primary queue without changing its state. */
        bool EnqueueExecutor(const shared_ptr<ExecutorType> &exec);

        /** Repeatedly claims pending executors and processes weighted task batches. */
        void WorkerLoop(int weight);

    private:
        atomic<detail::DefaultEventLoopState> state_;

        mutex mtx_;
        condition_variable cv_;

        deque<QueueNode> pending_;
        flat_hash_set<ExecutorID> queued_;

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

        DefaultEventLoop::CleanUp();
    }

    template<class T>
    void DefaultEventLoop<T>::Run(int num) {
        using detail::DefaultEventLoopState;

        // Only one caller may claim an event loop that has not been run before.
        if (auto expected = DefaultEventLoopState::kInitial; !state_.compare_exchange_strong(
            expected,
            DefaultEventLoopState::kRunning,
            std::memory_order_acq_rel,
            std::memory_order_acquire))
            return;

        if (num < 1)
            throw std::runtime_error("Number of workers must be greater than 0.");

        const auto weight = detail::CalculateWorkerWeight(num);

        // Additional workers run in owned threads; the caller is also a worker.
        if (num > 1) {
            workers_.reserve(num - 1);
            for (int idx = 0; idx < num - 1; idx++) {
                workers_.emplace_back([this, &weight, idx] { WorkerLoop(weight[idx]); });
            }
        }

        WorkerLoop(weight[num - 1]);

        for (auto &th: workers_) {
            if (th.joinable()) {
                th.join();
            }
        }

        CleanUp();
    }

    template<class T>
    void DefaultEventLoop<T>::Shutdown() {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorState;

        {
            // Serialize shutdown with executor creation and primary-queue updates.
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
                // Freeze the registry so every successfully built executor is covered.
                unique_lock executor_lock(exec_mtx_);
                for (const auto &[id, value] : exec_map_) {
                    auto exec = std::dynamic_pointer_cast<ExecutorType>(value);
                    if (exec == nullptr) {
                        continue;
                    }

                    // // Running callbacks may finish, but no remaining task may start.
                    auto state = exec->state_.exchange(DefaultExecutorState::kTerminated);
                    if (state == DefaultExecutorState::kIdle || state == DefaultExecutorState::kPending) {
                        // Existing primary nodes already provide a cleanup opportunity.
                        if (queued_.insert(id).second) {
                            pending_.emplace_back(id, exec);
                        }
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
    shared_ptr<Executor> DefaultEventLoop<T>::BuildExecutor() {
        assert(state_.load(std::memory_order_acquire) == detail::DefaultEventLoopState::kRunning);

        auto result = AbstractEventLoop::BuildExecutor();
        return IsRunning() ? result : nullptr;
    }

    template<class T>
    void DefaultEventLoop<T>::Execute(ExecutableType &&elem) {
        // The registry returns a short-lived strong reference for this submission only.
        auto exec = this->RandomExecutor();
        if (exec != nullptr) {
            auto temp = std::dynamic_pointer_cast<ExecutorType>(exec);
            if (temp != nullptr) {
                temp->Execute(std::move(elem));
            }
        }
    }

    template<class T>
    void DefaultEventLoop<T>::CleanUp() {
        // All worker-owned references have been released before this final publication.
        state_.store(detail::DefaultEventLoopState::kTerminated, std::memory_order_release);
    }

    template<class T>
    bool DefaultEventLoop<T>::EnqueueExecutor(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultEventLoopState;

        // Reject common shutdown races before promoting the weak reference.
        const auto state = state_.load(std::memory_order_acquire);
        if (state == DefaultEventLoopState::kShuttingDown || state == DefaultEventLoopState::kTerminated)
            return false;

        const auto id = exec->GetExecutorID();
        if (id.loop != this->GetEventLoopID())
            return false;

        {
            // Protect the primary queue and close the gap after the initial state check.
            unique_lock lock(mtx_);
            const auto current = state_.load(std::memory_order_acquire);
            if (current == DefaultEventLoopState::kShuttingDown || current == DefaultEventLoopState::kTerminated) {
                return false;
            }

            // At most one primary node may represent an executor at any time.
            if (queued_.insert(id).second) {
                pending_.emplace_back(id, exec);
            }
            else {
                return false;
            }
        }

        cv_.notify_one();
        return true;
    }

    template<class T>
    void DefaultEventLoop<T>::WorkerLoop(int weight) {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorState;

        while (true) {
            QueueNode node;

            {
                unique_lock lock(mtx_);
                // Shutdown makes the predicate true even when no cleanup node remains.
                cv_.wait(lock, [this] {
                    return !(state_.load(std::memory_order_acquire) == DefaultEventLoopState::kRunning && pending_.empty());
                });

                if (pending_.empty())
                    break;

                // Removing the ID transfers scheduling ownership to this worker.
                node = std::move(pending_.front());
                pending_.pop_front();
                queued_.erase(node.id);
            }

            auto exec = node.exec.lock();
            const auto id = node.id;

            // During loop-wide shutdown, primary nodes are cleanup tokens only.
            if (state_.load(std::memory_order_acquire) == DefaultEventLoopState::kShuttingDown) {
                this->DestroyExecutor(id);
                continue;
            }

            if (exec == nullptr) {
                this->DestroyExecutor(id);
                continue;
            }

            // Pending-to-running is the exclusive worker-ownership transition.
            if (auto expected = DefaultExecutorState::kPending; exec->state_.compare_exchange_strong( expected,
                DefaultExecutorState::kRunning,
                std::memory_order_acq_rel,
                std::memory_order_acquire)
            ) {
                // Process one weighted batch from the executor's secondary queue.
                const auto ret = exec->Process(weight);
                if (!ret) {
                    // Remaining work must be rescheduled unless the executor was terminated.
                    expected = exec->state_.load(std::memory_order_acquire);
                    while (expected == DefaultExecutorState::kRunning || expected == DefaultExecutorState::kDirty) {
                        if (exec->state_.compare_exchange_weak(expected,
                            DefaultExecutorState::kPending,
                            std::memory_order_acq_rel,
                            std::memory_order_acquire)
                        ) {
                            this->EnqueueExecutor(exec);
                            break;
                        }
                    }

                    // Process has returned, so this worker can dispose the executor directly.
                    if (expected == DefaultExecutorState::kTerminated) {
                        this->DestroyExecutor(id);
                    }
                    continue;
                }

                // A concurrent submission changes Running to Dirty and forces requeueing.
                expected = DefaultExecutorState::kRunning;
                if (exec->state_.compare_exchange_strong(expected,
                    DefaultExecutorState::kIdle,
                    std::memory_order_acq_rel,
                    std::memory_order_acquire)
                ) {
                    continue;
                }

                // The failed CAS already observed Dirty or Terminated; do not reload it.
                if (expected == DefaultExecutorState::kDirty && exec->state_.compare_exchange_strong(expected,
                    DefaultExecutorState::kPending,
                    std::memory_order_acq_rel,
                    std::memory_order_acquire)
                ) {
                    this->EnqueueExecutor(exec);
                } else if (expected == DefaultExecutorState::kTerminated) {
                    // Only shutdown can supersede Dirty while this worker still owns it.
                    this->DestroyExecutor(id);
                }
            } else {
                // A non-pending node represents a terminated or stale executor.
                this->DestroyExecutor(id);
            }
        }
    }
}
