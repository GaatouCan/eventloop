#pragma once

#include "AbstractEventLoop.h"
#include "DefaultExecutor.h"
#include "SignalWatcher.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <ranges>
#include <set>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>
#include <absl/cleanup/cleanup.h>
#include <spdlog/fmt/std.h>


namespace uranus::eventloop {

    namespace detail {
        /** Assigns batch-size divisors 1, 2 and 4 to approximately half, a quarter and the remaining workers. */
        inline std::vector<int> CalculateWorkerWeight(const int num) {
            if (num <= 0) {
                return {};
            }

            const int full_count = (num + 1) / 2;
            const int half_count = (num + 2) / 4;
            const int quarter_count = num - full_count - half_count;

            std::vector<int> result;
            result.reserve(num);
            result.insert(result.end(), full_count, 1);
            result.insert(result.end(), half_count, 2);
            result.insert(result.end(), quarter_count, 4);

            return result;
        }

        /** Timing wheel: 256 near slots plus 4 levels of 64 slots, 10ms per tick. */
        inline constexpr int      kTimerNearShift  = 8;
        inline constexpr uint32_t kTimerNearSize   = 1u << kTimerNearShift;
        inline constexpr uint32_t kTimerNearMask   = kTimerNearSize - 1;
        inline constexpr int      kTimerLevelShift = 6;
        inline constexpr uint32_t kTimerLevelSize  = 1u << kTimerLevelShift;
        inline constexpr uint32_t kTimerLevelMask  = kTimerLevelSize - 1;
        inline constexpr std::chrono::milliseconds kTimerTick{10};
    }

    using std::mutex;
    using std::shared_mutex;
    using std::condition_variable_any;
    using std::deque;
    using std::vector;
    using std::array;
    using std::jthread;
    using std::unique_lock;
    using std::lock_guard;
    using std::shared_lock;
    using std::unique_ptr;
    using std::shared_ptr;
    using std::atomic_flag;
    using std::stop_source;
    using std::stop_token;
    using std::atomic_uint32_t;
    using std::make_shared;
    
    template<class Ex>
    class DefaultEventLoop : public AbstractEventLoop<DefaultExecutor<Ex>> {

        template<class E>
        friend class DefaultExecutor;

        struct TimerNode final {
            ExecutorID executor_id;
            int64_t timer_id = -1;
            uint32_t expired = 0;
        };

    public:
        using ExecutableType = kClearType<Ex>;
        using ExecutorType = DefaultExecutor<ExecutableType>;
        using TimePoint = std::chrono::steady_clock::time_point;
        
        DefaultEventLoop();
        ~DefaultEventLoop() override;

        void Run(int num) override;
        void Start(int num) override;
        void ShutdownGracefully() override;

        [[nodiscard]] bool IsRunning() const override;

        void Execute(const ExecutorID &id, ExecutableType &&elem) override;

    protected:
        void RegisterExecutor(const shared_ptr<ExecutorType> &exec) override;

        uint32_t GetCurrentTick() const override;
        void ExpireAfter(const ExecutorID &eid, int64_t tick, int64_t tid) override;
        void ExpiredAt(const ExecutorID &eid, int64_t tick, int64_t tid) override;

        void OnConsoleSignal(const std::set<PendingSignal> &signals, ConsolSignalHandler &&handler) override;

    private:
        bool EnqueueExecutor(const shared_ptr<ExecutorType> &exec);

        void WorkerLooping(const stop_token& token, int weight);
        void TimerLooping(const stop_token &token);

    protected:
        vector<jthread> workers_;
        jthread timer_th_;

    private:
        inline static thread_local ExecutorType *kCurrentExecutor = nullptr;

        mutex mtx_;
        condition_variable_any cv_;
        deque<shared_ptr<ExecutorType>> pending_;

        atomic_flag initialed_;
        stop_source stop_source_;

#pragma region Timer definations
        mutable shared_mutex timer_mtx_;
        condition_variable_any timer_cv_;

        uint32_t cur_time_;
        array<vector<TimerNode>, detail::kTimerNearSize> near_;
        array<array<vector<TimerNode>, detail::kTimerLevelSize>, 4> levels_;
#pragma endregion

        flat_hash_map<PendingSignal, size_t> signal_map_;
        vector<ConsolSignalHandler> ctrl_cb_;
        PendingSignal last_signal_;
    };
}

#include "eventloop/internal/DefaultExecutor.inl"

namespace uranus::eventloop {

    template<class Ex>
    DefaultEventLoop<Ex>::DefaultEventLoop()
        : cur_time_(0),
          last_signal_(PendingSignal::kNone) {

    }

    template<class Ex>
    DefaultEventLoop<Ex>::~DefaultEventLoop() {
        // 停机契约：服务只能由外部显式调用 ShutdownGracefully 关停，析构假定已经停机。
        // join 阻塞是刻意的生命周期保证：忘调 Shutdown 就一直等在这里，而不是悄悄关停。
        // 因此析构必须发生在外部线程，禁止在 worker 回调里销毁事件循环（会自 join）。
        timer_th_.request_stop();
        if (timer_th_.joinable()) {
            timer_th_.join();
        }

        for (auto &th: workers_) {
            if (th.joinable()) {
                th.join();
            }
        }

#if defined(_WIN32) || defined(_WIN64)
        if (signal_map_.contains(PendingSignal::kCtrlClose) ||
            signal_map_.contains(PendingSignal::kCtrlLogoff) ||
            signal_map_.contains(PendingSignal::kCtrlShutdown)
        ) {
            SignalWatcher::Instance()->CleanCurrentSignal();
        }
#endif
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::Run(const int num) {
        if (initialed_.test(std::memory_order_acquire))
            return;

        if (num < 1)
            throw std::runtime_error("Number of workers must be greater than 0.");

        const auto weight = detail::CalculateWorkerWeight(num);

        // Validate and prepare weights before consuming the one-shot startup claim.
        if (initialed_.test_and_set(std::memory_order_acq_rel))
            return;

        {
            lock_guard lock{mtx_};
            timer_th_ = jthread([this](const stop_token &token) {
                this->TimerLooping(token);
            });

            // Additional workers run in owned threads; the caller is also a worker.
            if (num > 1) {
                workers_.reserve(num - 1);
                for (int idx = 0; idx < num - 1; idx++) {
                    workers_.emplace_back([this, weight = weight[idx]](const stop_token &token) {
                        this->WorkerLooping(token, weight);
                    });
                }
            }
        }

        // The caller has no jthread-local stop source; it observes the global source in WorkerLooping.
        this->WorkerLooping(stop_source_.get_token(), weight[num - 1]);
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::Start(const int num) {
        if (initialed_.test(std::memory_order_acquire))
            return;

        if (num < 1)
            throw std::runtime_error("Number of workers must be greater than 0.");

        const auto weight = detail::CalculateWorkerWeight(num);

        if (initialed_.test_and_set(std::memory_order_acq_rel))
            return;

        lock_guard lock{mtx_};
        timer_th_ = jthread([this](const stop_token &token) {
            this->TimerLooping(token);
        });

        // Every worker runs in an owned thread; the caller returns after startup.
        workers_.reserve(num);
        for (int idx = 0; idx < num; idx++) {
            workers_.emplace_back([this, weight = weight[idx]](const stop_token &token) {
                this->WorkerLooping(token, weight);
            });
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::ShutdownGracefully() {
        using detail::DefaultExecutorFlag;

        {
            // Serialize shutdown with primary-queue updates.
            lock_guard lock{mtx_};

            if (!initialed_.test(std::memory_order_acquire)) {
                assert(false && "Shutdown requires a started event loop.");
                return;
            }

            SPDLOG_INFO("EventLoop[{}] is shutting down", this->GetEventLoopID());

            // Close admission once. Woken workers must reacquire mtx_, so they cannot
            // observe an empty shutdown queue before the cleanup nodes below are ready.
            if (!stop_source_.request_stop())
                return;

            for (auto &val : workers_) {
                val.request_stop();
            }

            // Wake the timer sleep immediately; pending timers are discarded.
            timer_th_.request_stop();

            {
                // Registration checks loop shutdown under this lock, so every committed Start is covered.
                lock_guard exec_lock{this->exec_mtx_};
                for (const auto &val: this->exec_map_ | std::views::values) {
                    auto exec = std::dynamic_pointer_cast<ExecutorType>(val);
                    if (exec == nullptr)
                        continue;

                    // Running workers enqueue themselves for cleanup after their batch.
                    // Executors without a worker or primary node need a cleanup node here.
                    const auto previous = exec->state_.fetch_or(static_cast<unsigned>(DefaultExecutorFlag::kTerminated), std::memory_order_acq_rel);
                    if (!exec->queued_ && !(previous & static_cast<unsigned>(DefaultExecutorFlag::kRunning))) {
                        pending_.push_back(std::move(exec));
                        pending_.back()->queued_ = true;
                    }
                }
            }
        }

        // workers_ 只在 mtx_ 内增长，本函数也在 mtx_ 内逐个 request_stop，二者天然串行，
        // 上面的遍历因此覆盖所有已创建的 worker；全局 token 额外唤醒 Run 的调用者 worker。
        // 被唤醒的 worker 会排空 pending_ 里的清理节点后自行退出。
    }

    template<class Ex>
    bool DefaultEventLoop<Ex>::IsRunning() const {
        return initialed_.test(std::memory_order_acquire) && !stop_source_.stop_requested();
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::Execute(const ExecutorID &id, ExecutableType &&elem) {
        // The registry returns a short-lived strong reference for this submission only.
        auto exec = this->FindExecutor(id);
        if (exec != nullptr) {
            exec->Execute(std::move(elem));
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::RegisterExecutor(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultExecutorFlag;

        unsigned previous;
        {
            lock_guard lock{this->exec_mtx_};

            // A shutdown that has scanned the registry must reject later registrations.
            // If shutdown starts after this check, its scan waits for this registration.
            if (stop_source_.stop_requested()) {
                return;
            }

            previous = exec->state_.load(std::memory_order_acquire);
            if (previous & (static_cast<unsigned>(DefaultExecutorFlag::kInitialed) | static_cast<unsigned>(DefaultExecutorFlag::kTerminated))) {
                return;
            }

            const auto [it, inserted] = this->exec_map_.try_emplace(exec->GetExecutorID(), exec);
            if (!inserted) {
                return;
            }

            // Publish Initialed only if Shutdown has not won; preserve every Dirty publication.
            while (!exec->state_.compare_exchange_weak(previous,
                previous | static_cast<unsigned>(DefaultExecutorFlag::kInitialed),
                std::memory_order_acq_rel,
                std::memory_order_acquire)
            ) {
                if (previous & static_cast<unsigned>(DefaultExecutorFlag::kTerminated)) {
                    // The entry was never published outside this lock. Abandon it without Dispose or ID recycling.
                    this->exec_map_.erase(it);
                    return;
                }
            }

            SPDLOG_INFO("EventLoop[{}] add executor[{}]",
                this->GetEventLoopID(),
                exec->GetExecutorID().index
            );
        }

        // Earlier submissions are captured above; later producers observe Initialed and schedule themselves.
        // Release the registry lock before acquiring the primary-queue lock in EnqueueExecutor.
        if (previous & static_cast<unsigned>(DefaultExecutorFlag::kDirty)) {
            this->EnqueueExecutor(exec);
        }
    }

    template<class Ex>
    uint32_t DefaultEventLoop<Ex>::GetCurrentTick() const {
        shared_lock lock{timer_mtx_};
        return cur_time_;
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::ExpireAfter(const ExecutorID &eid, const int64_t tick, const int64_t tid) {
        using namespace detail;

        // Non-positive ticks are dispatched directly by DefaultExecutor::Timeout.
        if (tick <= 0 || stop_source_.stop_requested())
            return;

        const auto delta = static_cast<uint32_t>(std::min<int64_t>(tick, std::numeric_limits<int32_t>::max()));

        // Insertions before Start are anchored when the timer thread begins at cur_time_ == 0.
        // Read cur_time_ under the lock so the expiry and its placement use the same tick.
        lock_guard lock{timer_mtx_};

        TimerNode timer{
            .executor_id = eid,
            .timer_id = tid,
            .expired = cur_time_ + delta
        };

        const uint32_t expire = timer.expired;

        if ((expire | kTimerNearMask) == (cur_time_ | kTimerNearMask)) {
            near_[expire & kTimerNearMask].push_back(std::move(timer));
            return;
        }

        uint32_t mask = kTimerNearSize << kTimerLevelShift;
        int level = 0;
        for (; level < 3; level++) {
            if ((expire | (mask - 1)) == (cur_time_ | (mask - 1)))
                break;
            mask <<= kTimerLevelShift;
        }

        levels_[level][(expire >> (kTimerNearShift + level * kTimerLevelShift)) & kTimerLevelMask].push_back(std::move(timer));
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::ExpiredAt(const ExecutorID &eid, const int64_t tick, const int64_t tid) {
        using namespace detail;

        if (tick <= 0 || stop_source_.stop_requested())
            return;

        lock_guard lock{timer_mtx_};

        const auto delta = static_cast<uint32_t>(std::min<int64_t>(tick - static_cast<int64_t>(cur_time_), std::numeric_limits<int32_t>::max()));

        TimerNode timer{
            .executor_id = eid,
            .timer_id = tid,
            .expired = cur_time_ + delta
        };

        const uint32_t expire = timer.expired;

        if ((expire | kTimerNearMask) == (cur_time_ | kTimerNearMask)) {
            near_[expire & kTimerNearMask].push_back(std::move(timer));
            return;
        }

        uint32_t mask = kTimerNearSize << kTimerLevelShift;
        int level = 0;
        for (; level < 3; level++) {
            if ((expire | (mask - 1)) == (cur_time_ | (mask - 1)))
                break;
            mask <<= kTimerLevelShift;
        }

        levels_[level][(expire >> (kTimerNearShift + level * kTimerLevelShift)) & kTimerLevelMask].push_back(std::move(timer));
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::OnConsoleSignal(const std::set<PendingSignal> &signals, ConsolSignalHandler &&handler) {
        if (initialed_.test(std::memory_order_acquire)) {
            assert(false && "Signal handler must be registered before the event loop starts.");
            SPDLOG_WARN("EventLoop[{}] ignore signal handler registered after startup", this->GetEventLoopID());
            return;
        }

        if (!handler) {
            SPDLOG_WARN("EventLoop[{}] ignore empty signal handler", this->GetEventLoopID());
            return;
        }

        const auto idx = ctrl_cb_.size();
        ctrl_cb_.emplace_back(std::move(handler));

        for (const auto &sig : signals) {
            if (const auto it = signal_map_.find(sig); it != signal_map_.end()) {
                // 重复注册：路由到最新 handler，旧的保留在 ctrl_cb_ 中不回收。
                SPDLOG_WARN("EventLoop[{}] listen signal[{}] repeated, handler[{}] replaces handler[{}]",
                    this->GetEventLoopID(), static_cast<int>(sig), idx, it->second);
                it->second = idx;
                continue;
            }
            signal_map_.emplace(sig, idx);
        }
    }

    template<class Ex>
    bool DefaultEventLoop<Ex>::EnqueueExecutor(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultExecutorFlag;

        // Global shutdown is responsible for scheduling cleanup of registered executors.
        if (stop_source_.stop_requested())
            return false;

        {
            // Protect the primary queue and close the gap after the initial state check.
            lock_guard lock{mtx_};

            if (stop_source_.stop_requested()) {
                return false;
            }

            // Unstarted executors only buffer tasks; they never acquire a primary-queue reference.
            // A worker may have claimed the executor after the producer published Dirty.
            // Worker claims/releases use this lock; disposal retains Running to exclude late requeueing.
            const auto exec_state = exec->state_.load(std::memory_order_acquire);
            if (!(exec_state & static_cast<unsigned>(DefaultExecutorFlag::kInitialed)) ||
                exec->queued_ || (exec_state & static_cast<unsigned>(DefaultExecutorFlag::kRunning))
            ) {
                return false;
            }

            pending_.push_back(exec);
            exec->queued_ = true;

            SPDLOG_TRACE("EventLoop[{}] enqueue executor[{}]",
                this->GetEventLoopID(),
                exec->GetExecutorID().index
            );
        }

        cv_.notify_one();
        return true;
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::WorkerLooping(const stop_token &token, int weight) {
        using detail::DefaultExecutorFlag;

        SPDLOG_INFO("EventLoop[{}] worker runs with weight[{}] in thread[{}]",
            this->GetEventLoopID(),
            weight, std::this_thread::get_id()
        );

        while (true) {
            shared_ptr<ExecutorType> exec;

            {
                unique_lock lock{mtx_};
                // Stop wakes the worker but does not bypass pending executor cleanup.
                cv_.wait(lock, token, [this] {
                    return !pending_.empty();
                });

                if (pending_.empty())
                    break;

                // Transfer primary membership to worker ownership before releasing the lock.
                exec = std::move(pending_.front());
                pending_.pop_front();
                exec->queued_ = false;

                // Claim Running and clear old Dirty publications without overwriting the lifecycle flags.
                auto expected = exec->state_.load(std::memory_order_relaxed);
                while (!exec->state_.compare_exchange_weak(expected,
                    (expected & ~static_cast<unsigned>(DefaultExecutorFlag::kDirty)) |
                        static_cast<unsigned>(DefaultExecutorFlag::kRunning),
                    std::memory_order_acq_rel,
                    std::memory_order_acquire)
                ) {
                    // Retry using the updated flags supplied by the failed CAS.
                }
            }

            // Before Process starts, stopped executors can be disposed immediately.
            // Running stays set throughout disposal to exclude late requeueing.
            if (!exec->IsRunning()) {
                this->RemoveExecutor(exec);
                continue;
            }

            SPDLOG_TRACE("EventLoop[{}] dequeue executor[{}] and process it",
                this->GetEventLoopID(),
                exec->GetExecutorID().index
            );

            bool drained;

            {
                // 仅在处理任务期间标记执行上下文，退出时恢复外层上下文。
                auto *previous = std::exchange(kCurrentExecutor, exec.get());
                absl::Cleanup clean_up = [previous] {
                    kCurrentExecutor = previous;
                };

                drained = exec->Process(weight);
            }

            // Preserve Initialed/Terminated while releasing Running and capturing Dirty/Terminated together.
            // Earlier submissions/shutdowns are handled here; later callers observe no Running owner.
            {
                lock_guard lock(mtx_);

                const auto previous = exec->state_.fetch_and(~(static_cast<unsigned>(DefaultExecutorFlag::kRunning) | static_cast<unsigned>(DefaultExecutorFlag::kDirty)), std::memory_order_acq_rel);
                if (!drained || (previous & (static_cast<unsigned>(DefaultExecutorFlag::kDirty) | static_cast<unsigned>(DefaultExecutorFlag::kTerminated))) || !IsRunning()) {
                    // Give terminated executors one final queue turn before disposal.
                    // Publish directly under the lock so global shutdown cannot reject this cleanup node.
                    SPDLOG_TRACE("EventLoop[{}] enqueue executor[{}] in loop",
                        this->GetEventLoopID(),
                        exec->GetExecutorID().index
                    );

                    pending_.push_back(std::move(exec));
                    pending_.back()->queued_ = true;
                }
            }

            // 通知都放在锁外，避免被唤醒的 worker 立刻阻塞在 mtx_ 上。
            cv_.notify_one();
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::TimerLooping(const stop_token &token) {
        using std::chrono::steady_clock;
        using namespace detail;

        SPDLOG_INFO("EventLoop[{}] timer runs in thread[{}]",
            this->GetEventLoopID(),
            std::this_thread::get_id()
        );

        // Logical wall time of the current tick; advanced by whole ticks to avoid drift.
        auto last = steady_clock::now();

        vector<TimerNode> expired;
        vector<shared_ptr<ExecutorType>> targets;

        while (!token.stop_requested() && !stop_source_.stop_requested()) {
            {
                unique_lock lock{timer_mtx_};

                // Sleep to the next tick boundary; only a stop request wakes it early.
                // The wait releases timer_mtx_ so producers can insert meanwhile.
                timer_cv_.wait_until(lock, token, last + kTimerTick, []{ return false; });
            }

            if (token.stop_requested())
                break;

            const auto sig = SignalWatcher::Instance()->GetCurrentSignal();
            if (sig == PendingSignal::kNone) {
                // 粘滞信号已被 CleanCurrentSignal 清除，重新武装，允许同一信号再次触发。
                last_signal_ = PendingSignal::kNone;
            } else if (sig != last_signal_) {
                last_signal_ = sig;
                if (const auto it = signal_map_.find(sig); it != signal_map_.end()) {
                    std::invoke(ctrl_cb_[it->second], this);
                }
            }

            const auto base = last;
            const auto diff = (steady_clock::now() - base) / kTimerTick;
            last += diff * kTimerTick;

            for (int64_t step = 0; step < diff; step++) {
                if (token.stop_requested())
                    break;

                {
                    lock_guard lock{timer_mtx_};

                    // Shrift timers
                    if (const uint32_t ct = ++cur_time_; ct == 0) {
                        vector<TimerNode> list;
                        list.swap(levels_[3][0]);

                        for (auto &timer : list) {
                            const uint32_t expire = timer.expired;

                            if ((expire | kTimerNearMask) == (cur_time_ | kTimerNearMask)) {
                                near_[expire & kTimerNearMask].push_back(std::move(timer));
                                continue;
                            }

                            uint32_t mask = kTimerNearSize << kTimerLevelShift;
                            int level = 0;
                            for (; level < 3; level++) {
                                if ((expire | (mask - 1)) == (cur_time_ | (mask - 1)))
                                    break;
                                mask <<= kTimerLevelShift;
                            }

                            levels_[level][(expire >> (kTimerNearShift + level * kTimerLevelShift)) & kTimerLevelMask].push_back(std::move(timer));
                        }
                    } else {
                        uint32_t mask = kTimerNearSize;
                        uint32_t time = ct >> kTimerNearShift;
                        int level = 0;

                        // ct 的低位清零时向更高层级逐层下沉（对齐 skynet 时间轮的级联）。
                        // level3 的 idx = (ct >> 26) & 63 在 ct != 0 时恒不为 0，走不到 level 4；
                        // 即便走到，mask 左移溢出为 0 后 (mask - 1) 变全 1 也会终止循环，levels_[4] 越界不可达。
                        while ((ct & (mask - 1)) == 0) {
                            if (const uint32_t idx = time & kTimerLevelMask; idx != 0) {
                                vector<TimerNode> list;
                                list.swap(levels_[level][idx]);

                                for (auto &timer : list) {
                                    const uint32_t expire = timer.expired;

                                    if ((expire | kTimerNearMask) == (cur_time_ | kTimerNearMask)) {
                                        near_[expire & kTimerNearMask].push_back(std::move(timer));
                                        continue;
                                    }

                                    uint32_t mk = kTimerNearSize << kTimerLevelShift;
                                    int lv = 0;
                                    for (; lv < 3; lv++) {
                                        if ((expire | (mk - 1)) == (cur_time_ | (mk - 1)))
                                            break;
                                        mk <<= kTimerLevelShift;
                                    }

                                    levels_[lv][(expire >> (kTimerNearShift + lv * kTimerLevelShift)) & kTimerLevelMask].push_back(std::move(timer));
                                }

                                break;
                            }
                            mask <<= kTimerLevelShift;
                            time >>= kTimerLevelShift;
                            ++level;
                        }
                    }

                    // Find all expired timers
                    auto &slot = near_[cur_time_ & kTimerNearMask];
                    expired.insert(expired.end(), std::make_move_iterator(slot.begin()), std::make_move_iterator(slot.end()));
                    slot.clear();
                }

                // Dispatch outside timer_mtx_ so it stays a leaf lock; Execute may acquire mtx_ and exec_mtx_.
                if (!expired.empty()) {
                    targets.resize(expired.size());
                    {
                        shared_lock lock{this->exec_mtx_};
                        for (size_t idx = 0; idx < expired.size(); idx++) {
                            if (const auto it = this->exec_map_.find(expired[idx].executor_id); it != this->exec_map_.end()) {
                                targets[idx] = it->second;
                            }
                        }
                    }

                    for (size_t idx = 0; idx < expired.size(); idx++) {
                        const auto &exec = targets[idx];

                        if (exec == nullptr || !exec->IsRunning() || !exec->timeout_cb_)
                            continue;

                        ExecutableType elem = std::invoke(exec->timeout_cb_, expired[idx].timer_id, expired[idx].expired);
                        exec->Execute(std::move(elem));
                    }

                    expired.clear();
                    targets.clear();
                }
            }
        }

        SPDLOG_INFO("EventLoop[{}] timer exits", this->GetEventLoopID());
    }
}
