#pragma once

#include "eventloop/DefaultExecutor.h"

namespace uranus::eventloop {
    template<class T>
    void DefaultExecutor<T>::Execute(ExecutableType &&elem) {
        using detail::DefaultExecutorState;

        if (!IsRunning()) {
            return;
        }

        queue_.enqueue(std::move(elem));

        auto expected = state_.load(std::memory_order_acquire);
        while (true) {
            switch (expected) {
                case DefaultExecutorState::kIdle:
                    if (!state_.compare_exchange_weak(
                        expected,
                        DefaultExecutorState::kPending,
                        std::memory_order_acq_rel,
                        std::memory_order_acquire)) {
                        continue;
                    }

                    if (auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop())) {
                        loop->EnqueueExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
                    }
                    return;

                case DefaultExecutorState::kRunning:
                    if (!state_.compare_exchange_weak(
                        expected,
                        DefaultExecutorState::kDirty,
                        std::memory_order_acq_rel,
                        std::memory_order_acquire)) {
                        continue;
                    }
                    return;

                case DefaultExecutorState::kPending:
                case DefaultExecutorState::kDirty:
                case DefaultExecutorState::kTerminated:
                    return;
            }
        }
    }

    template<class T>
    bool DefaultExecutor<T>::Process(int weight) {
        const int length = queue_.size_approx();
        int count = std::ceil(length / weight);
        count = count > 1 ? count : 1;

        std::vector<ExecutableType> bulk;
        bulk.resize(count);

        const size_t num = queue_.try_dequeue_bulk(bulk.begin(), count);
        for (size_t idx = 0; idx < num; idx++) {
            if (state_.load() == detail::DefaultExecutorState::kTerminated)
                return false;

            if (!GetEventLoop()->IsRunning())
                return false;

            this->OnExecute(std::move(bulk[idx]));
        }

        const size_t rest = queue_.size_approx();
        return rest == 0;
    }

    template<class T>
    void DefaultExecutor<T>::Shutdown() {
        using detail::DefaultExecutorState;

        auto expect = state_.load(std::memory_order_acquire);
        while (expect == DefaultExecutorState::kIdle
            || expect == DefaultExecutorState::kPending
            || expect == DefaultExecutorState::kRunning
            || expect == DefaultExecutorState::kDirty
        ) {
            if (state_.compare_exchange_weak(expect, DefaultExecutorState::kTerminated, std::memory_order_acq_rel, std::memory_order_acquire)) {
                // When the Executor is in the kRunning or kDirty state,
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

    template<class T>
    bool DefaultExecutor<T>::IsRunning() const {
        return state_.load(std::memory_order_acquire) != detail::DefaultExecutorState::kTerminated && GetEventLoop()->IsRunning();
    }
}
