#include "eventloop/DefaultExecutor.h"
#include "eventloop/DefaultEventLoop.h"

namespace uranus::actor {
    // DefaultExecutor::DefaultExecutor(DefaultEventLoop *loop, const ExecutorID &id)
    //     : AbstractExecutor(loop, id),
    //       state_(detail::DefaultExecutorState::kIdle) {
    // }
    //
    // DefaultExecutor::~DefaultExecutor() {
    //     // Clear the queue
    //     {
    //         decltype(queue_) temp;
    //         queue_.swap(temp);
    //     }
    //
    //     if (close_cb_) {
    //         std::invoke(close_cb_);
    //     }
    // }
    //
    // void DefaultExecutor::Execute(Runnable &&task) {
    //     using detail::DefaultExecutorState;
    //
    //     const auto state = state_.load();
    //     if (state != DefaultExecutorState::kIdle
    //         && state != DefaultExecutorState::kPending
    //         && state != DefaultExecutorState::kRunning
    //     )
    //         return;
    //
    //     queue_.enqueue(std::move(task));
    //     dynamic_cast<DefaultEventLoop *>(GetEventLoop())->PushExecutor(std::dynamic_pointer_cast<DefaultExecutor>(shared_from_this()));
    // }
    //
    // void DefaultExecutor::Dispose(Runnable &&func) {
    //     close_cb_ = std::move(func);
    // }
    //
    // void DefaultExecutor::Shutdown() {
    //     using detail::DefaultExecutorState;
    //
    //     auto expect = state_.load(std::memory_order_acquire);
    //     while (expect == DefaultExecutorState::kIdle
    //         || expect == DefaultExecutorState::kPending
    //         || expect == DefaultExecutorState::kRunning
    //     ) {
    //         if (state_.compare_exchange_weak(expect, DefaultExecutorState::kTerminated, std::memory_order_acq_rel, std::memory_order_acquire)) {
    //             // When the Executor is in the kRunning state,
    //             // calling ::Shutdown to change the state will interrupt ::Process and re-enqueue it at the end of the loop.
    //             // Only when the Executor is in the kIdle state does it need to be enqueued here.
    //             if (expect == DefaultExecutorState::kIdle) {
    //                 auto *loop = dynamic_cast<DefaultEventLoop *>(GetEventLoop());
    //                 loop->PushExecutor(std::dynamic_pointer_cast<DefaultExecutor>(shared_from_this()));
    //             }
    //             return;
    //         }
    //     }
    // }
    //
    // bool DefaultExecutor::Process(int weight) {
    //     const int length = queue_.size_approx();
    //     // FIXME: 根据权重计算该处理多少任务
    //     const int count = length;
    //
    //     std::vector<Runnable> bulk;
    //     bulk.resize(count);
    //
    //     const size_t num = queue_.try_dequeue_bulk(bulk.begin(), count);
    //     for (size_t idx = 0; idx < num; idx++) {
    //         if (state_.load() == detail::DefaultExecutorState::kTerminated)
    //             return false;
    //
    //         try {
    //             std::invoke(bulk[idx]);
    //         } catch (...) {
    //             // FIXME: Caught exception
    //         }
    //     }
    //
    //     const size_t rest = queue_.size_approx();
    //     return rest == 0;
    // }
}
