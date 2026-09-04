#pragma once

#include "eventloop/AbstractEventLoop.h"
#include "eventloop/DefaultExecutor.h"

#include <deque>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <vector>
#include <memory>
#include <atomic>

#include <absl/container/flat_hash_set.h>


namespace uranus::eventloop {

    namespace detail {
        enum class DefaultEventLoopState {
            kInitial,
            kRunning,
            kShuttingDown,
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

    template<class Ex>
    requires std::derived_from<Ex, DefaultExecutor<typename Ex::type>>
    class DefaultEventLoop : public AbstractEventLoop {

    public:
        using type = Ex::type;

    private:
        friend class DefaultExecutor<typename Ex::type>;

        struct QueueNode final {
            ExecutorID id;
            weak_ptr<Ex> exec;
        };

    public:
        DefaultEventLoop();
        ~DefaultEventLoop() override;

        void Run(int num) override;
        void Shutdown() override;

        void Execute(type &&elem);

    protected:
        void CleanUp() override;

    private:
        bool EnqueueExecutor(const weak_ptr<Ex> &exec);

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
    template<class Ex>
    requires std::derived_from<Ex, DefaultExecutor<typename Ex::type>>
    DefaultEventLoop<Ex>::DefaultEventLoop()
        : state_(detail::DefaultEventLoopState::kInitial) {

    }

    template<class Ex>
    requires std::derived_from<Ex, DefaultExecutor<typename Ex::type>>
    DefaultEventLoop<Ex>::~DefaultEventLoop() {
        for (auto &th: workers_) {
            if (th.joinable()) {
                th.join();
            }
        }

        DefaultEventLoop::CleanUp();
    }

    template<class Ex>
    requires std::derived_from<Ex, DefaultExecutor<typename Ex::type>>
    void DefaultEventLoop<Ex>::Run(int num) {
        using detail::DefaultEventLoopState;

        if (auto expected = DefaultEventLoopState::kInitial; !state_.compare_exchange_strong(expected, DefaultEventLoopState::kRunning))
            return;

        if (num < 1)
            throw std::runtime_error("Number of workers must be greater than 0.");

        const auto weight = detail::CalculateWorkerWeight(num);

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

    template<class Ex>
    requires std::derived_from<Ex, DefaultExecutor<typename Ex::type>>
    void DefaultEventLoop<Ex>::Shutdown() {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorState;

        auto expected = DefaultEventLoopState::kInitial;
        if (state_.compare_exchange_strong(expected, DefaultEventLoopState::kTerminated)) {
            workers_.clear();
            this->CleanUp();
            return;
        }

        const auto snapshot = this->GetAllExecutors();

        {
            unique_lock lock(mtx_);
            if (state_.load() != DefaultEventLoopState::kRunning)
                return;

            for (const auto &val : snapshot) {
                auto temp = std::dynamic_pointer_cast<Ex>(val);
                if (temp == nullptr)
                    continue;

                if (const auto id = temp->GetExecutorID(); queued_.insert(id).second) {
                    temp->state_.store(DefaultExecutorState::kTerminated);
                    pending_.emplace_back(id, temp);
                }
            }

            state_.store(DefaultEventLoopState::kShuttingDown);
        }

        cv_.notify_all();
    }

    template<class Ex>
    requires std::derived_from<Ex, DefaultExecutor<typename Ex::type>>
    void DefaultEventLoop<Ex>::Execute(type &&elem) {
        auto exec = this->RandomExecutor();
        if (exec != nullptr) {
            auto temp = std::dynamic_pointer_cast<Ex>(exec);
            if (temp != nullptr) {
                temp->Execute(std::move(elem));
            }
        }
    }

    template<class Ex>
    requires std::derived_from<Ex, DefaultExecutor<typename Ex::type>>
    void DefaultEventLoop<Ex>::CleanUp() {
        state_.store(detail::DefaultEventLoopState::kTerminated);
    }

    template<class Ex>
    requires std::derived_from<Ex, DefaultExecutor<typename Ex::type>>
    bool DefaultEventLoop<Ex>::EnqueueExecutor(const weak_ptr<Ex> &exec) {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorState;

        const auto state = state_.load();
        if (state == DefaultEventLoopState::kShuttingDown || state == DefaultEventLoopState::kTerminated)
            return false;

        const auto temp = exec.lock();
        if (temp == nullptr)
            return false;

        const auto id = temp->GetExecutorID();
        if (id.loop != this->GetEventLoopID())
            return false;

        auto expected = temp->state_.load();

        // Already queued
        if (expected == DefaultExecutorState::kPending) {
            return true;
        }

        // Enqueue by terminated
        if (expected == DefaultExecutorState::kTerminated) {
            unique_lock lock(mtx_);
            if (queued_.insert(id).second) {
                pending_.emplace_back(id, exec);
                cv_.notify_one();
            }
            return true;
        }

        while (expected == DefaultExecutorState::kIdle || expected == DefaultExecutorState::kRunning) {
            if (temp->state_.compare_exchange_weak(expected, DefaultExecutorState::kPending, std::memory_order_acq_rel, std::memory_order_acquire)) {
                {
                    unique_lock lock(mtx_);
                    if (queued_.insert(id).second) {
                        pending_.emplace_back(id, exec);
                        cv_.notify_one();
                    }
                }
                return true;
            }
        }

        return false;
    }

    template<class Ex>
    requires std::derived_from<Ex, DefaultExecutor<typename Ex::type>>
    void DefaultEventLoop<Ex>::WorkerLoop(int weight) {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorState;

        while (true) {
            QueueNode node;

            {
                unique_lock lock(mtx_);
                cv_.wait(lock, [this] {
                    return !(state_.load() == DefaultEventLoopState::kRunning && pending_.empty());
                });

                if (pending_.empty())
                    break;

                node = std::move(pending_.front());
                pending_.pop_front();
                queued_.erase(node.id);
            }

            auto exec = node.exec.lock();
            const auto id = node.id;

            if (state_.load() == DefaultEventLoopState::kShuttingDown) {
                this->DestroyExecutor(id);
                continue;
            }

            if (exec == nullptr) {
                this->DestroyExecutor(id);
                continue;
            }

            if (auto expected = DefaultExecutorState::kPending; exec->state_.compare_exchange_strong(expected, DefaultExecutorState::kRunning)) {
                const auto ret = exec->Process(weight);
                if (!ret) {
                    this->EnqueueExecutor(exec);
                    continue;
                }

                expected = DefaultExecutorState::kRunning;
                if (!exec->state_.compare_exchange_strong(expected, DefaultExecutorState::kIdle)) {
                    this->EnqueueExecutor(exec);
                }
            } else {
                this->DestroyExecutor(id);
            }
        }
    }
}
