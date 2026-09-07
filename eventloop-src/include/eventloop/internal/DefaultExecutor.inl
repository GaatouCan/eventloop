#pragma once

#include "eventloop/DefaultExecutor.h"

namespace uranus::eventloop {
    template<class T>
    DefaultExecutor<T>::DefaultExecutor(EventLoopType *loop, const ExecutorID &id)
        : AbstractExecutor(loop, id),
          state_(0),
          // producer_token_(queue_),
          consumer_token_(queue_) {

    }

    template<class T>
    DefaultExecutor<T>::~DefaultExecutor() {

    }

    template<class T>
    void DefaultExecutor<T>::Start() {
        if (auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop())) {
            loop->RegisterExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class T>
    void DefaultExecutor<T>::Execute(ExecutableType &&elem) {
        using detail::DefaultExecutorFlag;

        // Avoid extending the lifetime of work after either owner has stopped.
        if (!IsRunning()) {
            return;
        }

        // Publish the task to the secondary queue before advertising schedulability.
        if (!queue_.enqueue(std::move(elem))) {
            return;
        }

        // Always publish, even when Dirty is already set, so the worker acquires every enqueue.
        const auto previous = state_.fetch_or((unsigned)DefaultExecutorFlag::kDirty, std::memory_order_acq_rel);
        if (previous & ((unsigned)DefaultExecutorFlag::kRunning | (unsigned)DefaultExecutorFlag::kTerminated)) {
            // The worker or the shutdown caller already owns the scheduling responsibility.
            return;
        }

        // Without a worker owner, this producer owes a primary-queue opportunity.
        if (auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop())) {
            loop->EnqueueExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class T>
    bool DefaultExecutor<T>::Process(int weight) {
        using detail::DefaultExecutorFlag;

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
            if (state_.load(std::memory_order_acquire) & (unsigned)DefaultExecutorFlag::kTerminated)
                return false;

            if (!GetEventLoop()->IsRunning())
                return false;

            this->ProcessExecutable(std::move(bulk[idx]));
        }

        // A full batch may leave work behind. Dirty covers submissions during this batch.
        // size_approx() controls the budget only; it never decides whether to leave the primary queue.
        return num < count;
    }

    template<class T>
    void DefaultExecutor<T>::DisposeExecutable(ExecutableType &&elem) {

    }

    template<class T>
    void DefaultExecutor<T>::Dispose() {
        using detail::DefaultExecutorFlag;

        // Keep retained handles closed, retain worker ownership and acquire completed publications.
        // This does not wait for producers that passed IsRunning but have not published yet.
        state_.fetch_or((unsigned)DefaultExecutorFlag::kRunning | (unsigned)DefaultExecutorFlag::kTerminated, std::memory_order_acq_rel);

        bool ret = true;
        while (ret) {
            // Discard pending work, including the last item, before invoking the close callback.
            ExecutableType item;
            if (ret = queue_.try_dequeue(consumer_token_, item); ret) {
                this->DisposeExecutable(std::move(item));
            }
        }
    }

    template<class T>
    void DefaultExecutor<T>::Shutdown() {
        using detail::DefaultExecutorFlag;

        const auto previous = state_.fetch_or((unsigned)DefaultExecutorFlag::kTerminated, std::memory_order_acq_rel);
        // A running worker captures Terminated when releasing Running and queues cleanup itself.
        // Repeated shutdown requests already have a worker or caller responsible for cleanup.
        if (previous & ((unsigned)DefaultExecutorFlag::kTerminated | (unsigned)DefaultExecutorFlag::kRunning)) {
            return;
        }

        // With no worker owner, request a cleanup node; primary-queue membership is checked under its lock.
        if (auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop())) {
            loop->EnqueueExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class T>
    bool DefaultExecutor<T>::IsRunning() const {
        // Short-circuit on executor termination before touching the non-owning loop pointer.
        return !(state_.load(std::memory_order_acquire) & (unsigned)detail::DefaultExecutorFlag::kTerminated)
            && GetEventLoop()->IsRunning();
    }
}
