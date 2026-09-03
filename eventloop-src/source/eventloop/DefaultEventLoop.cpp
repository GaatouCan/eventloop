#include "eventloop/DefaultEventLoop.h"
#include "eventloop/DefaultExecutor.h"

namespace uranus::actor {
    // DefaultEventLoop::DefaultEventLoop()
    //     : state_(detail::DefaultEventLoopState::kInitial) {
    // }
    //
    // DefaultEventLoop::~DefaultEventLoop() {
    //     for (auto &th: workers_) {
    //         if (th.joinable()) {
    //             th.join();
    //         }
    //     }
    //
    //     CleanUp();
    // }
    //
    // void DefaultEventLoop::Run(const int num) {
    //     if (auto expected = detail::DefaultEventLoopState::kInitial; !state_.compare_exchange_strong(expected, detail::DefaultEventLoopState::kRunning))
    //         return;
    //
    //     if (num < 1)
    //         throw std::runtime_error("Number of workers must be greater than 0.");
    //
    //     if (num > 1) {
    //         workers_.reserve(num - 1);
    //         for (int idx = 0; idx < num - 1; idx++) {
    //             workers_.emplace_back([this] { WorkerLoop(); });
    //         }
    //     }
    //
    //     WorkerLoop();
    //
    //     for (auto &th: workers_) {
    //         if (th.joinable()) {
    //             th.join();
    //         }
    //     }
    //
    //     CleanUp();
    // }
    //
    // void DefaultEventLoop::Shutdown() {
    //     using detail::DefaultEventLoopState;
    //     using detail::DefaultExecutorState;
    //
    //     auto expected = DefaultEventLoopState::kInitial;
    //     if (state_.compare_exchange_strong(expected, DefaultEventLoopState::kTerminated)) {
    //         workers_.clear();
    //         this->CleanUp();
    //         return;
    //     }
    //
    //     const auto snapshot = this->GetAllExecutors();
    //
    //     {
    //         unique_lock lock(mtx_);
    //         if (state_.load() != DefaultEventLoopState::kRunning)
    //             return;
    //
    //         for (const auto &val : snapshot) {
    //             const auto exec = std::dynamic_pointer_cast<DefaultExecutor>(val);
    //             if (exec == nullptr)
    //                 continue;
    //
    //             if (const auto id = exec->GetExecutorID(); queued_.insert(id).second) {
    //                 exec->state_.store(DefaultExecutorState::kTerminated);
    //                 pending_.emplace_back(id, exec);
    //             }
    //         }
    //
    //         state_.store(DefaultEventLoopState::kShuttingDown);
    //     }
    //
    //     cv_.notify_all();
    // }
    //
    // void DefaultEventLoop::CleanUp() {
    //     state_.store(detail::DefaultEventLoopState::kTerminated);
    // }
    //
    // bool DefaultEventLoop::PushExecutor(const weak_ptr<DefaultExecutor> &exec) {
    //     using detail::DefaultEventLoopState;
    //     using detail::DefaultExecutorState;
    //
    //     const auto state = state_.load();
    //     if (state == DefaultEventLoopState::kShuttingDown || state == DefaultEventLoopState::kTerminated)
    //         return false;
    //
    //     const auto temp = exec.lock();
    //     if (temp == nullptr)
    //         return false;
    //
    //     const auto id = temp->GetExecutorID();
    //     if (id.loop != GetEventLoopID())
    //         return false;
    //
    //     auto expected = temp->state_.load();
    //
    //     // Already queued
    //     if (expected == DefaultExecutorState::kPending) {
    //         return true;
    //     }
    //
    //     // Enqueue by terminated
    //     if (expected == DefaultExecutorState::kTerminated) {
    //         unique_lock lock(mtx_);
    //         if (queued_.insert(id).second) {
    //             pending_.emplace_back(id, exec);
    //             cv_.notify_one();
    //         }
    //         return true;
    //     }
    //
    //     while (expected == DefaultExecutorState::kIdle || expected == DefaultExecutorState::kRunning) {
    //         if (temp->state_.compare_exchange_weak(expected, DefaultExecutorState::kPending, std::memory_order_acq_rel, std::memory_order_acquire)) {
    //             {
    //                 unique_lock lock(mtx_);
    //                 if (queued_.insert(id).second) {
    //                     pending_.emplace_back(id, exec);
    //                     cv_.notify_one();
    //                 }
    //             }
    //             return true;
    //         }
    //     }
    //
    //     return false;
    // }
    //
    // void DefaultEventLoop::WorkerLoop() {
    //     using detail::DefaultEventLoopState;
    //     using detail::DefaultExecutorState;
    //
    //     while (true) {
    //         QueueNode node;
    //
    //         {
    //             unique_lock lock(mtx_);
    //             cv_.wait(lock, [this] {
    //                 return !(state_.load() == DefaultEventLoopState::kRunning && pending_.empty());
    //             });
    //
    //             if (pending_.empty())
    //                 break;
    //
    //             node = std::move(pending_.front());
    //             pending_.pop_front();
    //             queued_.erase(node.id);
    //         }
    //
    //         auto exec = node.exec.lock();
    //         const auto id = node.id;
    //
    //         if (state_.load() == DefaultEventLoopState::kShuttingDown) {
    //             DestroyExecutor(id);
    //             continue;
    //         }
    //
    //         if (exec == nullptr) {
    //             DestroyExecutor(id);
    //             continue;
    //         }
    //
    //         if (auto expected = DefaultExecutorState::kPending; exec->state_.compare_exchange_strong(expected, DefaultExecutorState::kRunning)) {
    //             const auto ret = exec->Process(-1);
    //             if (!ret) {
    //                 PushExecutor(exec);
    //                 continue;
    //             }
    //
    //             expected = DefaultExecutorState::kRunning;
    //             if (!exec->state_.compare_exchange_strong(expected, DefaultExecutorState::kIdle)) {
    //                 PushExecutor(exec);
    //             }
    //         } else {
    //             DestroyExecutor(id);
    //         }
    //     }
    // }
    //
    // shared_ptr<AbstractExecutor> DefaultEventLoop::CreateExecutor(const ExecutorID &id) {
    //     auto exec = make_shared<DefaultExecutor>(this, id);
    //     return exec;
    // }
}
