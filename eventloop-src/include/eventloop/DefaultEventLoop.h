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

        void Run(int num) override;
        void Shutdown() override;

        [[nodiscard]] bool IsRunning() const override;

        shared_ptr<Executor> BuildExecutor() override;

        void Execute(ExecutableType &&elem);

    protected:
        void CleanUp() override;

    private:
        bool EnqueueExecutor(const weak_ptr<ExecutorType> &exec);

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

    template<class T>
    void DefaultEventLoop<T>::Shutdown() {
        using detail::DefaultEventLoopState;
        using detail::DefaultExecutorState;

        {
            unique_lock lifecycle_lock(mtx_);

            auto expected = DefaultEventLoopState::kRunning;
            if (!state_.compare_exchange_strong(
                expected,
                DefaultEventLoopState::kShuttingDown,
                std::memory_order_acq_rel,
                std::memory_order_acquire)) {
                assert(expected != DefaultEventLoopState::kInitial);
                return;
                }

            {
                unique_lock executor_lock(exec_mtx_);
                for (const auto &[id, value] : exec_map_) {
                    auto exec = std::dynamic_pointer_cast<ExecutorType>(value);
                    if (exec == nullptr) {
                        continue;
                    }

                    exec->state_.store(DefaultExecutorState::kTerminated, std::memory_order_release);
                    if (queued_.insert(id).second) {
                        pending_.emplace_back(id, exec);
                    }
                }
            }
        }

        cv_.notify_all();
    }

    template<class T>
    bool DefaultEventLoop<T>::IsRunning() const {
        return state_.load() == detail::DefaultEventLoopState::kRunning;
    }

    template<class T>
    shared_ptr<Executor> DefaultEventLoop<T>::BuildExecutor() {
        unique_lock lifecycleLock(mtx_);

        const bool running = IsRunning();
        assert(running);
        if (!running) {
            return nullptr;
        }

        return AbstractEventLoop::BuildExecutor();
    }

    template<class T>
    void DefaultEventLoop<T>::Execute(ExecutableType &&elem) {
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
        state_.store(detail::DefaultEventLoopState::kTerminated);
    }

    template<class T>
    bool DefaultEventLoop<T>::EnqueueExecutor(const weak_ptr<ExecutorType> &exec) {
        using detail::DefaultEventLoopState;

        const auto state = state_.load(std::memory_order_acquire);
        if (state == DefaultEventLoopState::kShuttingDown || state == DefaultEventLoopState::kTerminated)
            return false;

        const auto temp = exec.lock();
        if (temp == nullptr)
            return false;

        const auto id = temp->GetExecutorID();
        if (id.loop != this->GetEventLoopID())
            return false;

        {
            unique_lock lock(mtx_);
            const auto current = state_.load(std::memory_order_acquire);
            if (current == DefaultEventLoopState::kShuttingDown || current == DefaultEventLoopState::kTerminated) {
                return false;
            }

            if (queued_.insert(id).second) {
                pending_.emplace_back(id, exec);
                cv_.notify_one();
            }
        }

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
                const auto requeue = [this, &exec] {
                    auto current = exec->state_.load(std::memory_order_acquire);
                    while (current == DefaultExecutorState::kRunning || current == DefaultExecutorState::kDirty) {
                        if (exec->state_.compare_exchange_weak(
                            current,
                            DefaultExecutorState::kPending,
                            std::memory_order_acq_rel,
                            std::memory_order_acquire)) {
                            this->EnqueueExecutor(exec);
                            return;
                        }
                    }

                    if (current == DefaultExecutorState::kTerminated) {
                        this->EnqueueExecutor(exec);
                    }
                };

                const auto ret = exec->Process(weight);
                if (!ret) {
                    requeue();
                    continue;
                }

                expected = DefaultExecutorState::kRunning;
                if (!exec->state_.compare_exchange_strong(expected, DefaultExecutorState::kIdle)) {
                    requeue();
                }
            } else {
                this->DestroyExecutor(id);
            }
        }
    }
}
