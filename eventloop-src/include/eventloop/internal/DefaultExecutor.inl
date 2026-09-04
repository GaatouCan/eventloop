#pragma once

#include "eventloop/DefaultExecutor.h"

namespace uranus::eventloop {
    template<class T>
    void DefaultExecutor<T>::Execute(ExecutableType &&elem) {
        using detail::DefaultExecutorState;

        const auto state = state_.load();
        if (state != DefaultExecutorState::kIdle
            && state != DefaultExecutorState::kPending
            && state != DefaultExecutorState::kRunning
        )
            return;

        queue_.enqueue(std::move(elem));

        if (auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop())) {
            loop->EnqueueExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class T>
    void DefaultExecutor<T>::Shutdown() {
        using detail::DefaultExecutorState;

        auto expect = state_.load(std::memory_order_acquire);
        while (expect == DefaultExecutorState::kIdle
            || expect == DefaultExecutorState::kPending
            || expect == DefaultExecutorState::kRunning
        ) {
            if (state_.compare_exchange_weak(expect, DefaultExecutorState::kTerminated, std::memory_order_acq_rel, std::memory_order_acquire)) {
                // When the Executor is in the kRunning state,
                // calling ::Shutdown to change the state will interrupt ::Process and re-enqueue it at the end of the loop.
                // Only when the Executor is in the kIdle state does it need to be enqueued here.
                if (expect == DefaultExecutorState::kIdle) {
                    auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop());
                    loop->EnqueueExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
                }
                return;
            }
        }
    }
}