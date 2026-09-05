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
        if (previous & kRunning) {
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
            if (terminated_.test(std::memory_order_acquire))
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
        // Global shutdown may be observed before its registry scan marks this executor.
        terminated_.test_and_set(std::memory_order_acq_rel);
        // Retain the worker's ownership and acquire submissions published after the batch began.
        // This does not wait for producers that passed IsRunning but have not published yet.
        actived_.exchange(kRunning, std::memory_order_acq_rel);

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
        if (terminated_.test_and_set(std::memory_order_acq_rel)) {
            return;
        }

        // Check membership and worker ownership under the primary lock, even if currently running.
        // This also synchronizes termination with the worker's final decision to release ownership.
        if (auto *loop = dynamic_cast<EventLoopType *>(this->GetEventLoop())) {
            loop->EnqueueExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class T>
    bool DefaultExecutor<T>::IsRunning() const {
        // Short-circuit on executor termination before touching the non-owning loop pointer.
        return !terminated_.test(std::memory_order_acquire)
            && GetEventLoop()->IsRunning();
    }
}
