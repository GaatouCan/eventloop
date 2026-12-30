#pragma once

#include <algorithm>
#include <array>
#include <cassert>

namespace uranus::eventloop {

    using std::memory_order_acquire;
    using std::memory_order_relaxed;
    using std::memory_order_release;
    using std::memory_order_acq_rel;

    template<class Ex>
    DefaultExecutor<Ex>::DefaultExecutor(EventLoopType *loop, const ExecutorID &id)
        : AbstractExecutor<ExecutableType>(loop, id),
          state_(0),
          token_(queue_),
          repeatedTick_(-1) {
        assert(dynamic_cast<DefaultEventLoop<ExecutableType> *>(this->eventloop()) != nullptr);
    }

    template<class Ex>
    DefaultExecutor<Ex>::~DefaultExecutor() {
    }

    template<class Ex>
    void DefaultExecutor<Ex>::start() {
        using detail::DefaultExecutorFlag;

        assert(timeout_ != nullptr);

        // 初始化位和终止位都不可逆，重复启动或先停机后启动均不再注册。
        static constexpr auto kCheckFlag = (unsigned)DefaultExecutorFlag::kInitialed | (unsigned)DefaultExecutorFlag::kTerminated;
        if (state_.load(memory_order_acquire) & kCheckFlag) {
            return;
        }

        if (auto *loop = dynamic_cast<DefaultEventLoop<ExecutableType> *>(this->eventloop())) {
            SPDLOG_INFO("Executor[{}-{}] try to register to eventloop", this->id().loop, this->id().index);
            loop->emplace(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class Ex>
    void DefaultExecutor<Ex>::execute(ExecutableType &&elem) {
        using detail::DefaultExecutorFlag;

        // 未注册时允许缓存，终止后或所属事件循环已停止时拒绝提交。
        const auto state = state_.load(memory_order_acquire);
        if (
            (state & (unsigned)DefaultExecutorFlag::kTerminated) ||
            ((state & (unsigned)DefaultExecutorFlag::kInitialed) && this->eventloop()->isTerminated())
        ) {
            return;
        }

        // 必须先完成二级队列入队，再通过原子状态向调度者发布，不能颠倒。
        if (!queue_.enqueue(std::move(elem))) {
            return;
        }

        // 即使脏标记已置位也要执行原子读改写，发布本次入队并观察执行权交接。
        const auto previous = state_.fetch_or((unsigned) DefaultExecutorFlag::kDirty, memory_order_acq_rel);
        if (
            !(previous & (unsigned) DefaultExecutorFlag::kInitialed) ||
            (previous & ((unsigned)DefaultExecutorFlag::kRunning | (unsigned)DefaultExecutorFlag::kTerminated))
        ) {
            // 未注册的由注册路径接手，正在执行或已终止的由工作线程或停机路径接手。
            return;
        }

        // 无工作线程持有执行权时请求一级队列调度，是否已入队由锁内判断。
        if (auto *loop = dynamic_cast<DefaultEventLoop<ExecutableType> *>(this->eventloop())) {
            SPDLOG_TRACE("Executor[{}-{}] received element and enqueue", this->id().loop, this->id().index);
            loop->enqueue(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class Ex>
    void DefaultExecutor<Ex>::expiresAfter(int64_t tick, int64_t id) {
        auto *loop = dynamic_cast<DefaultEventLoop<ExecutableType> *>(this->eventloop());
        if (tick <= 0) {
            ExecutableType elem = std::invoke(timeout_, id, loop->getCurrentTick());
            this->execute(std::move(elem));
            return;
        }

        loop->expiresAfter(this->id(), tick, id);
    }

    template<class Ex>
    void DefaultExecutor<Ex>::expiresAt(const int64_t tick, const int64_t id) {
        auto *loop = dynamic_cast<DefaultEventLoop<ExecutableType> *>(this->eventloop());

        if (const uint32_t cur = loop->getCurrentTick(); tick <= static_cast<int64_t>(cur)) {
            ExecutableType elem = std::invoke(timeout_, id, cur);
            this->execute(std::move(elem));
            return;
        }

        loop->expiresAt(this->id(), tick, id);
    }

    template<class Ex>
    uint32_t DefaultExecutor<Ex>::getCurrentTick() const {
        const auto *loop = dynamic_cast<const DefaultEventLoop<ExecutableType> *>(this->eventloop());
        return loop->getCurrentTick();
    }

    template<class Ex>
    void DefaultExecutor<Ex>::onTimeout(TimeoutCallback &&func) {
        timeout_ = std::move(func);
    }

    template<class Ex>
    void DefaultExecutor<Ex>::onRepeatedTick(RepeatedCallback &&func) {
        repeatedCallback_ = std::move(func);
    }

    template<class Ex>
    void DefaultExecutor<Ex>::setRepeatedTick(const int64_t tick) {
        repeatedTick_ = tick;
    }

    template<class Ex>
    void DefaultExecutor<Ex>::beginProcess() {
        // 空函数体即可
    }

    template<class Ex>
    bool DefaultExecutor<Ex>::process(const int weight) {
        // 近似队列长度只用于计算批次预算，不能用于判断是否已排空。
        const size_t length = queue_.size_approx();
        const auto divisor = static_cast<size_t>(weight);
        size_t count = length / divisor + (length % divisor != 0);
        count = std::clamp(count, std::size_t{1}, kMaxBatchSize);

        // 同一工作线程串行处理各批次，复用缓冲区可避免每批都初始化整个数组。
        thread_local std::array<ExecutableType, kMaxBatchSize> bulk{};

        const size_t num = queue_.try_dequeue_bulk(token_, bulk.begin(), count);
        SPDLOG_TRACE("Executor[{}-{}] dequeue {} element(s)", this->id().loop, this->id().index, num);

        this->beginProcess();

        // 已出队的整批任务执行完毕，停机判断保留在批次边界。
        for (size_t idx = 0; idx < num; idx++) {
            SPDLOG_TRACE("Executor[{}-{}] processing[{}/{}]...", this->id().loop, this->id().index, idx, num);
            this->handleExecutable(std::move(bulk[idx]));
        }

        // 批次结束时只重置本批用过的槽位，释放处理后仍由缓冲区持有的资源。
        for (size_t idx = 0; idx < num; idx++) {
            bulk[idx] = ExecutableType{};
        }

        this->afterProcess();

        // 取满时可能仍有剩余任务，并发提交是否需要补调度由脏标记判定。
        return num < count;
    }

    template<class Ex>
    void DefaultExecutor<Ex>::afterProcess() {
        // 空函数体即可
    }

    template<class Ex>
    void DefaultExecutor<Ex>::dispose() {
        using detail::DefaultExecutorFlag;

        // 保留执行位和终止位，阻止迟到的提交者重新调度。
        // 获取此前完成的任务发布，但不等待已通过入口检查的生产者。
        state_.fetch_or((unsigned)DefaultExecutorFlag::kRunning | (unsigned)DefaultExecutorFlag::kTerminated, memory_order_acq_rel);

        bool ret = true;
        while (ret) {
            // 每个任务在本轮循环结束时销毁，避免资源一直保留到清理结束。
            ExecutableType item;
            if (ret = queue_.try_dequeue(token_, item); ret) {
                SPDLOG_TRACE("Executor[{}-{}] dispose element...", this->id().loop, this->id().index);
                this->disposeExecutable(std::move(item));
            }
        }
    }

    template<class Ex>
    DefaultExecutor<Ex> *DefaultExecutor<Ex>::currentInThreadExecutor() {
        return DefaultEventLoop<Ex>::kCurrentExecutor;
    }

    template<class Ex>
    void DefaultExecutor<Ex>::shutdown() {
        using detail::DefaultExecutorFlag;

        // 原子追加终止位，并依据旧执行位确定谁负责安排清理。
        const auto previous = state_.fetch_or((unsigned) DefaultExecutorFlag::kTerminated, memory_order_acq_rel);
        // 未注册时只封闭后续注册；已有终止请求或工作线程接管时不重复调度。
        if (!(previous & (unsigned)DefaultExecutorFlag::kInitialed) || (previous & ((unsigned)DefaultExecutorFlag::kTerminated | (unsigned)DefaultExecutorFlag::kRunning))) {
            return;
        }

        // 空闲且已注册的执行器需要一个清理节点，入队去重由一级队列锁完成。
        if (auto *loop = dynamic_cast<DefaultEventLoop<ExecutableType> *>(this->eventloop())) {
            SPDLOG_INFO("Executor[{}-{}] shutdown and enqueue", this->id().loop, this->id().index);
            loop->enqueue(std::dynamic_pointer_cast<DefaultExecutor>(this->shared_from_this()));
        }
    }

    template<class Ex>
    bool DefaultExecutor<Ex>::isRunning() const {
        using detail::DefaultExecutorFlag;

        static constexpr auto kCheckFlag = (unsigned)DefaultExecutorFlag::kInitialed | (unsigned)DefaultExecutorFlag::kTerminated;

        // 先检查不可逆状态，已终止的句柄无需解引用不拥有生命周期的事件循环指针。
        const auto state = state_.load(memory_order_acquire);
        return (state & kCheckFlag) == (unsigned)DefaultExecutorFlag::kInitialed && this->eventloop()->isRunning();
    }

    template<class Ex>
    bool DefaultExecutor<Ex>::isTerminated() const {
        using detail::DefaultExecutorFlag;
        return (state_.load(memory_order_acquire) & (unsigned)DefaultExecutorFlag::kTerminated) != 0;
    }

    template<class Ex>
    bool DefaultExecutor<Ex>::inLoopThread() const {
        return DefaultEventLoop<Ex>::kCurrentExecutor == this;
    }
}
