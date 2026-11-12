#pragma once

#include "eventloop/DefaultExecutor.h"

#include <algorithm>
#include <cassert>
#include <spdlog/spdlog.h>

namespace uranus::eventloop {
    template<class Ex>
    DefaultExecutor<Ex>::DefaultExecutor(EventLoopType *loop)
        : AbstractExecutor<ExecutableType>(loop),
          state_(0),
          consumer_token_(queue_) {
        assert(dynamic_cast<DefaultEventLoop<ExecutableType> *>(this->eventloop()) != nullptr);
    }

    template<class Ex>
    DefaultExecutor<Ex>::~DefaultExecutor() {

    }

    template<class Ex>
    void DefaultExecutor<Ex>::start() {
        using detail::DefaultExecutorFlag;

        assert(timeout_cb_ != nullptr);

        // Shutdown before Start permanently abandons this executor without scheduling disposal.
        if (state_.load(std::memory_order_acquire) & ((unsigned)DefaultExecutorFlag::kInitialed | (unsigned)DefaultExecutorFlag::kTerminated)
        ) {
            return;
        }

        if (auto *loop = this->getDefaultEventLoop()) {
            SPDLOG_INFO("Executor[{:p}] try to register to event loop[{:p}]",
                static_cast<const void *>(this),
                static_cast<const void *>(loop)
            );
            loop->emplaceExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class Ex>
    void DefaultExecutor<Ex>::execute(ExecutableType &&elem) {
        using detail::DefaultExecutorFlag;

        // Unstarted executors may buffer work without entering the scheduler.
        const auto state = state_.load(std::memory_order_acquire);
        if ((state & (unsigned)DefaultExecutorFlag::kTerminated)
            || ((state & (unsigned)DefaultExecutorFlag::kInitialed) && !this->eventloop()->isRunning())) {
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
        if (auto *loop = this->getDefaultEventLoop()) {
            SPDLOG_TRACE("Executor[{:p}] received element and enqueue",
                static_cast<const void *>(this)
            );
            loop->enqueueExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class Ex>
    void DefaultExecutor<Ex>::expiresAfter(int64_t tick, int64_t id) {
        auto *loop = this->getDefaultEventLoop();
        if (tick <= 0) {
            ExecutableType elem = std::invoke(timeout_cb_, id, loop->getCurrentTick());
            this->execute(std::move(elem));
            return;
        }

        loop->expiresAfter(this->shared_from_this(), tick, id);
    }

    template<class Ex>
    void DefaultExecutor<Ex>::expiresAt(const int64_t tick, const int64_t id) {
        auto *loop = this->getDefaultEventLoop();

        if (const uint32_t cur = loop->getCurrentTick(); tick <= static_cast<int64_t>(cur)) {
            ExecutableType elem = std::invoke(timeout_cb_, id, cur);
            this->execute(std::move(elem));
            return;
        }

        loop->expiresAt(this->shared_from_this(), tick, id);
    }

    template<class Ex>
    uint32_t DefaultExecutor<Ex>::getCurrentTick() const {
        return this->getDefaultEventLoop()->getCurrentTick();
    }

    template<class Ex>
    DefaultEventLoop<Ex> *DefaultExecutor<Ex>::getDefaultEventLoop() const {
        return dynamic_cast<DefaultEventLoop<ExecutableType> *>(this->eventloop());
    }

    template<class Ex>
    void DefaultExecutor<Ex>::onTimeout(TimeoutCallback &&func) {
        timeout_cb_ = std::move(func);
    }

    template<class Ex>
    bool DefaultExecutor<Ex>::process(int weight) {
        // Capture a bounded batch so one executor cannot monopolize a worker.
        const size_t length = queue_.size_approx();
        const auto divisor = static_cast<size_t>(weight);
        size_t count = length / divisor + (length % divisor != 0);
        count = std::clamp(count, std::size_t{1}, kMaxBatchSize);

        std::vector<ExecutableType> bulk;
        bulk.resize(count);

        const size_t num = queue_.try_dequeue_bulk(consumer_token_, bulk.begin(), count);

        SPDLOG_TRACE("Executor[{:p}] dequeue {} element(s)",
            static_cast<const void *>(this),
            num
        );

        for (size_t idx = 0; idx < num; idx++) {
            // Check shutdown at every task boundary; an active callback may finish.
            // if (!IsRunning())
            //     return false;

            SPDLOG_TRACE("Executor[{:p}] processing[{}/{}]...",
                static_cast<const void *>(this),
                idx, num
            );
            this->handleExecutable(std::move(bulk[idx]));
        }

        // A full batch may leave work behind. Dirty covers submissions during this batch.
        // size_approx() controls the budget only; it never decides whether to leave the primary queue.
        return num < count;
    }

    // template<class Ex>
    // void DefaultExecutor<Ex>::disposeExecutable(ExecutableType &&elem) {
    //
    // }

    template<class Ex>
    void DefaultExecutor<Ex>::dispose() {
        using detail::DefaultExecutorFlag;

        // Keep retained handles closed, retain worker ownership and acquire completed publications.
        // This does not wait for producers that passed submission checks but have not published yet.
        state_.fetch_or((unsigned)DefaultExecutorFlag::kRunning | (unsigned)DefaultExecutorFlag::kTerminated, std::memory_order_acq_rel);

        bool ret = true;
        while (ret) {
            // The local item is destroyed after its cleanup hook, before the next dequeue.
            ExecutableType item;
            if (ret = queue_.try_dequeue(consumer_token_, item); ret) {
                SPDLOG_TRACE("Executor[{:p}] dispose element...",
                    static_cast<const void *>(this)
                );
                this->disposeExecutable(std::move(item));
            }
        }
    }

    template<class Ex>
    void DefaultExecutor<Ex>::shutdown() {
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
        if (auto *loop = this->getDefaultEventLoop()) {
            SPDLOG_INFO("Executor[{:p}] shutdown and enqueue",
                static_cast<const void *>(this)
            );
            loop->enqueueExecutor(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class Ex>
    bool DefaultExecutor<Ex>::isRunning() const {
        using detail::DefaultExecutorFlag;

        // Return false for unstarted or terminated executors before consulting the non-owning loop pointer.
        const auto state = state_.load(std::memory_order_acquire);
        return (state & ((unsigned)DefaultExecutorFlag::kInitialed | (unsigned)DefaultExecutorFlag::kTerminated))
            == (unsigned)DefaultExecutorFlag::kInitialed
            && this->eventloop()->isRunning();
    }

    template<class Ex>
    bool DefaultExecutor<Ex>::isTerminated() const {
        return (state_.load(std::memory_order_acquire) & static_cast<unsigned>(detail::DefaultExecutorFlag::kTerminated)) != 0;
    }

    template<class Ex>
    bool DefaultExecutor<Ex>::runInThread() const {
        return DefaultEventLoop<Ex>::kCurrentExecutor == this;
    }
}
