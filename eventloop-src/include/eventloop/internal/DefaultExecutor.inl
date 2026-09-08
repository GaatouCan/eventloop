#pragma once

#include "eventloop/DefaultExecutor.h"

namespace uranus::eventloop {
    template<class Derived, class Ex, class LoopType>
    DefaultExecutor<Derived, Ex, LoopType>::DefaultExecutor(EventLoopType *loop, const ExecutorID &id)
        : AbstractExecutor<Ex, LoopType>(loop, id),
          state_(0),
          consumer_token_(queue_) {

    }

    template<class Derived, class Ex, class LoopType>
    DefaultExecutor<Derived, Ex, LoopType>::~DefaultExecutor() {

    }

    template<class Derived, class Ex, class LoopType>
    void DefaultExecutor<Derived, Ex, LoopType>::Start() {
        using detail::DefaultExecutorFlag;

        // Shutdown before Start permanently abandons this executor without scheduling disposal.
        if (state_.load(std::memory_order_acquire)
            & ((unsigned)DefaultExecutorFlag::kInitialed | (unsigned)DefaultExecutorFlag::kTerminated)) {
            return;
        }

        if (auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop())) {
            loop->RegisterExecutor(std::dynamic_pointer_cast<Derived>(this->shared_from_this()));
        }
    }

    template<class Derived, class Ex, class LoopType>
    void DefaultExecutor<Derived, Ex, LoopType>::Execute(ExecutableType &&elem) {
        using detail::DefaultExecutorFlag;

        // Unstarted executors may buffer work without entering the scheduler.
        const auto state = state_.load(std::memory_order_acquire);
        if ((state & (unsigned)DefaultExecutorFlag::kTerminated)
            || ((state & (unsigned)DefaultExecutorFlag::kInitialed) && !this->GetEventLoop()->IsRunning())) {
            return;
        }

        // Publish the task to the secondary queue before advertising schedulability.
        if (!queue_.enqueue(std::move(elem))) {
            return;
        }

        // Always publish, even when Dirty is already set, so the worker acquires every enqueue.
        const auto previous = state_.fetch_or((unsigned)DefaultExecutorFlag::kDirty, std::memory_order_acq_rel);
        if (!(previous & (unsigned)DefaultExecutorFlag::kInitialed)
            || (previous & ((unsigned)DefaultExecutorFlag::kRunning | (unsigned)DefaultExecutorFlag::kTerminated))) {
            // Start captures buffered work; an existing worker or shutdown caller handles started executors.
            return;
        }

        // Without a worker owner, this producer owes a primary-queue opportunity.
        if (auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop())) {
            loop->EnqueueExecutor(std::dynamic_pointer_cast<Derived>(this->shared_from_this()));
        }
    }

    template<class Derived, class Ex, class LoopType>
    bool DefaultExecutor<Derived, Ex, LoopType>::Process(int weight) {
        // Capture a bounded batch so one executor cannot monopolize a worker.
        const size_t length = queue_.size_approx();
        const auto divisor = static_cast<size_t>(weight);
        size_t count = length / divisor + (length % divisor != 0);
        count = count > 1 ? count : 1;

        std::vector<ExecutableType> bulk;
        bulk.resize(count);

        const size_t num = queue_.try_dequeue_bulk(consumer_token_, bulk.begin(), count);
        for (size_t idx = 0; idx < num; idx++) {
            // Check shutdown at every task boundary; an active callback may finish.
            if (!IsRunning())
                return false;

            this->ProcessExecutable(std::move(bulk[idx]));
        }

        // A full batch may leave work behind. Dirty covers submissions during this batch.
        // size_approx() controls the budget only; it never decides whether to leave the primary queue.
        return num < count;
    }

    template<class Derived, class Ex, class LoopType>
    void DefaultExecutor<Derived, Ex, LoopType>::DisposeExecutable(ExecutableType &&elem) {

    }

    template<class Derived, class Ex, class LoopType>
    void DefaultExecutor<Derived, Ex, LoopType>::Dispose() {
        using detail::DefaultExecutorFlag;

        // Keep retained handles closed, retain worker ownership and acquire completed publications.
        // This does not wait for producers that passed submission checks but have not published yet.
        state_.fetch_or((unsigned)DefaultExecutorFlag::kRunning | (unsigned)DefaultExecutorFlag::kTerminated, std::memory_order_acq_rel);

        bool ret = true;
        while (ret) {
            // The local item is destroyed after its cleanup hook, before the next dequeue.
            ExecutableType item;
            if (ret = queue_.try_dequeue(consumer_token_, item); ret) {
                this->DisposeExecutable(std::move(item));
            }
        }
    }

    template<class Derived, class Ex, class LoopType>
    void DefaultExecutor<Derived, Ex, LoopType>::Shutdown() {
        using detail::DefaultExecutorFlag;

        const auto previous = state_.fetch_or((unsigned)DefaultExecutorFlag::kTerminated, std::memory_order_acq_rel);
        // A running worker captures Terminated when releasing Running and queues cleanup itself.
        // Before Start, retain Terminated to prevent registration, but never request disposal.
        // For started executors, repeated requests already have a worker or caller responsible for cleanup.
        if (!(previous & (unsigned)DefaultExecutorFlag::kInitialed)
            || (previous & ((unsigned)DefaultExecutorFlag::kTerminated | (unsigned)DefaultExecutorFlag::kRunning))) {
            return;
        }

        // With no worker owner, request a cleanup node; primary-queue membership is checked under its lock.
        if (auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop())) {
            loop->EnqueueExecutor(std::dynamic_pointer_cast<Derived>(this->shared_from_this()));
        }
    }

    template<class Derived, class Ex, class LoopType>
    bool DefaultExecutor<Derived, Ex, LoopType>::IsRunning() const {
        using detail::DefaultExecutorFlag;

        // Return false for unstarted or terminated executors before consulting the non-owning loop pointer.
        const auto state = state_.load(std::memory_order_acquire);
        return (state & ((unsigned)DefaultExecutorFlag::kInitialed | (unsigned)DefaultExecutorFlag::kTerminated))
            == (unsigned)DefaultExecutorFlag::kInitialed
            && this->GetEventLoop()->IsRunning();
    }
}
