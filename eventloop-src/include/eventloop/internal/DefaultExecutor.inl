#pragma once

#include "eventloop/DefaultExecutor.h"

namespace uranus::eventloop {
    template<class T>
    void DefaultExecutor<T>::Execute(ExecutableType &&elem) {
        // Avoid extending the lifetime of work after either owner has stopped.
        if (!IsRunning()) {
            return;
        }

        // Publish the task to the secondary queue before advertising schedulability.
        if (!queue_.enqueue(std::move(elem))) {
            return;
        }

        // Always publish, even when Dirty is already set, so the worker acquires every enqueue.
        const auto previous = actived_.fetch_or(kDirty, std::memory_order_acq_rel);
        if (previous & (kRunning | kTerminated)) {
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
        // Capture a bounded batch so one executor cannot monopolize a worker.
        const size_t length = queue_.size_approx();
        const auto divisor = static_cast<size_t>(weight);
        size_t count = length / divisor + (length % divisor != 0);
        count = count > 1 ? count : 1;

        std::vector<ExecutableType> bulk;
        bulk.resize(count);

        const size_t num = queue_.try_dequeue_bulk(bulk.begin(), count);
        for (size_t idx = 0; idx < num; idx++) {
            // Check shutdown at every task boundary; an active callback may finish.
            if (actived_.load(std::memory_order_acquire) & kTerminated)
                return false;

            if (!GetEventLoop()->IsRunning())
                return false;

            this->HandleExecutable(std::move(bulk[idx]));
        }

        // A full batch may leave work behind. Dirty covers submissions during this batch.
        // size_approx() controls the budget only; it never decides whether to leave the primary queue.
        return num < count;
    }

    template<class T>
    void DefaultExecutor<T>::Dispose() {
        // Keep retained handles closed, retain worker ownership and acquire completed publications.
        // This does not wait for producers that passed IsRunning but have not published yet.
        actived_.fetch_or(kRunning | kTerminated, std::memory_order_acq_rel);

        {
            ExecutableType item;
            while (queue_.try_dequeue(item)) {
                // Discard pending work, including the last item, before invoking the close callback.
            }
        }

        if (close_cb_) {
            std::invoke(close_cb_);
        }
    }

    template<class T>
    void DefaultExecutor<T>::Shutdown() {
        const auto previous = actived_.fetch_or(kTerminated, std::memory_order_acq_rel);
        // A running worker captures Terminated when releasing Running and queues cleanup itself.
        // Repeated shutdown requests already have a worker or caller responsible for cleanup.
        if (previous & (kTerminated | kRunning)) {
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
        return !(actived_.load(std::memory_order_acquire) & kTerminated)
            && GetEventLoop()->IsRunning();
    }
}
