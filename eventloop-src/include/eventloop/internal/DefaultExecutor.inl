#pragma once

#include "eventloop/DefaultExecutor.h"

namespace uranus::eventloop {
    template<class T>
    void DefaultExecutor<T>::Execute(ExecutableType &&elem) {
        using detail::DefaultExecutorState;

        // Avoid extending the lifetime of work after either owner has stopped.
        if (!IsRunning()) {
            return;
        }

        // Publish the task to the secondary queue before advertising schedulability.
        queue_.enqueue(std::move(elem));

        auto expected = state_.load(std::memory_order_acquire);
        while (true) {
            switch (expected) {
                case DefaultExecutorState::kIdle:
                    // The producer that claims Idle is responsible for primary enqueueing.
                    if (!state_.compare_exchange_weak(expected,
                        DefaultExecutorState::kPending,
                        std::memory_order_acq_rel,
                        std::memory_order_acquire)
                    ) {
                        continue;
                    }

                    if (auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop())) {
                        loop->EnqueueExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
                    }
                    return;

                case DefaultExecutorState::kRunning:
                    // Mark new work without placing a worker-owned executor in the primary queue.
                    if (!state_.compare_exchange_weak(expected,
                        DefaultExecutorState::kDirty,
                        std::memory_order_acq_rel,
                        std::memory_order_acquire)
                    ) {
                        continue;
                    }
                    return;

                case DefaultExecutorState::kPending:
                case DefaultExecutorState::kDirty:
                case DefaultExecutorState::kTerminated:
                    // Pending and Dirty already guarantee handling; Terminated rejects work.
                    return;
            }
        }
    }

    template<class T>
    bool DefaultExecutor<T>::Process(int weight) {
        // Capture a bounded batch so one executor cannot monopolize a worker.
        const size_t length = queue_.size_approx();
        int count = std::ceil(length / weight);
        count = count > 1 ? count : 1;

        std::vector<ExecutableType> bulk;
        bulk.resize(count);

        const size_t num = queue_.try_dequeue_bulk(bulk.begin(), count);
        for (size_t idx = 0; idx < num; idx++) {
            // Check shutdown at every task boundary; an active callback may finish.
            if (state_.load(std::memory_order_acquire) == detail::DefaultExecutorState::kTerminated)
                return false;

            if (!GetEventLoop()->IsRunning())
                return false;

            this->HandleExecutable(std::move(bulk[idx]));
        }

        const size_t rest = length - num;
        return rest == 0;
    }

    template<class T>
    void DefaultExecutor<T>::Dispose() {
        ExecutableType item;
        while (queue_.try_dequeue(item)) {
            // DO Nothing
        }

        if (close_cb_) {
            std::invoke(close_cb_);
        }
    }

    template<class T>
    void DefaultExecutor<T>::Shutdown() {
        using detail::DefaultExecutorState;

        // Termination wins over every schedulable or worker-owned state.
        auto expect = state_.load(std::memory_order_acquire);
        while (expect == DefaultExecutorState::kIdle
            || expect == DefaultExecutorState::kPending
            || expect == DefaultExecutorState::kRunning
            || expect == DefaultExecutorState::kDirty
        ) {
            if (state_.compare_exchange_weak(expect,
                DefaultExecutorState::kTerminated,
                std::memory_order_acq_rel,
                std::memory_order_acquire)
            ) {
                // When the Executor is in the kRunning or kDirty state,
                // calling ::Shutdown to change the state will interrupt ::Process and re-enqueue it at the end of the loop.
                // Only when the Executor is in the kIdle state does it need to be enqueued here.
                if (expect == DefaultExecutorState::kIdle) {
                    // Idle executors need an explicit primary cleanup token.
                    auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop());
                    loop->EnqueueExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
                }
                return;
            }
        }
    }

    template<class T>
    bool DefaultExecutor<T>::IsRunning() const {
        // Short-circuit on executor termination before touching the non-owning loop pointer.
        return state_.load(std::memory_order_acquire) != detail::DefaultExecutorState::kTerminated
            && GetEventLoop()->IsRunning();
    }
}
