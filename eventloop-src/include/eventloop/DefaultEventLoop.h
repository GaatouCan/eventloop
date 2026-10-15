#pragma once

#include "AbstractEventLoop.h"
#include "DefaultExecutor.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <vector>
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

        /** Skynet-style hierarchical timing wheel: 256 near slots plus 4 levels of 64 slots, 10ms per tick. */
        inline constexpr int      kTimerNearShift  = 8;
        inline constexpr uint32_t kTimerNearSize   = 1u << kTimerNearShift;
        inline constexpr uint32_t kTimerNearMask   = kTimerNearSize - 1;
        inline constexpr int      kTimerLevelShift = 6;
        inline constexpr uint32_t kTimerLevelSize  = 1u << kTimerLevelShift;
        inline constexpr uint32_t kTimerLevelMask  = kTimerLevelSize - 1;
        inline constexpr std::chrono::milliseconds kTimerTick{10};
    }

    using std::mutex;
    using std::condition_variable_any;
    using std::deque;
    using std::vector;
    using std::array;
    using std::jthread;
    using std::unique_lock;
    using std::unique_ptr;
    using std::shared_ptr;
    using std::atomic_flag;
    using std::stop_source;
    using std::stop_token;
    using std::make_shared;
    
    template<class E>
    class DefaultExecutor;

    template<class Ex>
    class AbstractExecutor;

    /**
     * Two-level event-loop scheduler for a concrete executable type.
     *
     * Only started executors enter the primary queue, which retains them until
     * a worker takes ownership. Each executor owns its secondary task queue.
     * Shutdown coordinates registered executors; objects still awaiting Start
     * remain under their callers' ownership.
     */
    template<class Ex>
    class DefaultEventLoop : public AbstractEventLoop<DefaultExecutor<Ex>> {

        template<class E>
        friend class DefaultExecutor;

        struct TimerNode final {
            ExecutorID executor_id;
            TimerID timer_id = -1;
            uint32_t expired = 0;
        };

    public:
        using ExecutableType = kClearType<Ex>;
        using ExecutorType = DefaultExecutor<ExecutableType>;
        using TimePoint = std::chrono::steady_clock::time_point;
        
        DefaultEventLoop();
        ~DefaultEventLoop() override;

        /**
         * Starts num workers once, including the calling thread. Returns when the caller's
         * worker finishes cleanup; destruction joins the spawned workers. Later calls return immediately.
         */
        void Run(int num) override;

        /** Starts num owned worker threads once and returns without waiting for their completion. */
        void Start(int num) override;

        /**
         * Requests shutdown for registered executors and wakes workers, without waiting
         * for callbacks or disposal to finish. Unstarted executors remain unregistered.
         */
        void ShutdownGracefully() override;

        /** Returns true after startup and before a stop request; cleanup may continue after this becomes false. */
        [[nodiscard]] bool IsRunning() const override;

        /** Submits through an arbitrary registered executor; does nothing when the registry is empty. */
        void Execute(const ExecutorID &id, ExecutableType &&elem) override;

    protected:
        /**
         * Registers once and publishes kInitialed unless the executor or loop has shut down.
         * Schedules buffered work after releasing exec_mtx_.
         */
        void RegisterExecutor(const shared_ptr<ExecutorType> &exec) override;

        void Timeout(const ExecutorID &eid, int64_t tick, TimerID tid) override;

    private:
        /**
         * Adds a started executor when it is neither queued nor owned by a worker.
         * Local termination may request a cleanup entry; global shutdown rejects new entries here.
         * Returns whether an entry was added.
         */
        bool EnqueueExecutor(const shared_ptr<ExecutorType> &exec);

        /**
         * Claims executors for batch processing or disposal and requeues unfinished work.
         * A jthread stop request enters the same global shutdown/cleanup path as Shutdown.
         * Pass an empty token for the caller's worker. Exits only when shutdown has emptied
         * the primary queue; other workers may still be active and requeue their own cleanup.
         */
        void WorkerLooping(const stop_token& token, int weight);

        /**
         * Advances the timing wheel once per 10ms tick, catching up on missed ticks, and
         * dispatches expired timers outside timer_mtx_. Exits on its own or the global stop request.
         */
        void TimerLooping(const stop_token &token);

        /** Inserts a timer by its absolute expiry tick; requires timer_mtx_. */
        void EmplaceTimer(TimerNode &&timer);

        /** Redistributes one level slot into lower levels; requires timer_mtx_. */
        void MoveTimerList(int level, uint32_t idx);

        /** Advances time_ by one tick and cascades the due level slot; requires timer_mtx_. */
        void ShiftTimers();

        /** Moves the current near slot into out; requires timer_mtx_. */
        void CollectTimers(vector<TimerNode> &out);

        /** Builds timeout tasks through each executor's callback and submits them; must not hold timer_mtx_. */
        void DispatchTimers(const vector<TimerNode> &expired, TimePoint now);

    protected:
        /** Owns num workers in async mode, or num - 1 when BlockingRun supplies the caller's worker. */
        vector<jthread> workers_;

        jthread timer_th_;

    private:
        /**
         * Protects pending_, executor queued_ flags and worker claims/releases of kRunning.
         * When both loop locks are needed, acquire this before exec_mtx_.
         */
        mutex mtx_;
        /** Wakes workers for primary-queue work or a loop shutdown request. */
        condition_variable_any cv_;
        /** Primary FIFO of strong references, with at most one queued entry per executor. */
        deque<shared_ptr<ExecutorType>> pending_;

        /** One-shot startup claim; never cleared, including after shutdown. */
        atomic_flag initialed_;

        /** Global stop state; requested under mtx_ before registered-executor cleanup is published. */
        stop_source stop_source_;

        /** Protects the timing wheel. Leaf lock: never acquire mtx_ or exec_mtx_ while holding it. */
        mutex timer_mtx_;
        condition_variable_any timer_cv_;

        uint32_t cur_time_;
        array<vector<TimerNode>, detail::kTimerNearSize> near_;
        array<array<vector<TimerNode>, detail::kTimerLevelSize>, 4> levels_;
    };
}

#include "eventloop/internal/DefaultExecutor.inl"

namespace uranus::eventloop {
    template<class Ex>
    DefaultEventLoop<Ex>::DefaultEventLoop()
        : cur_time_(0) {

    }

    template<class Ex>
    DefaultEventLoop<Ex>::~DefaultEventLoop() {
        if (timer_th_.joinable()) {
            timer_th_.join();
        }

        // Shutdown is externally driven. Join explicitly before jthread destruction so
        // automatic stop requests do not replace the event loop's cleanup protocol.
        for (auto &th: workers_) {
            if (th.joinable()) {
                th.join();
            }
        }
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
            unique_lock lock{mtx_};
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

        // The caller has no jthread-local stop source; it observes the global source in WorkerLoop.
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


        unique_lock lock{mtx_};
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
            unique_lock lifecycle_lock(mtx_);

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
                unique_lock executor_lock(this->exec_mtx_);
                for (const auto &val: this->exec_map_ | std::views::values) {
                    const auto exec = std::dynamic_pointer_cast<ExecutorType>(val);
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

        // The global token wakes every interruptible wait, including workers created
        // after the request. Shutdown never touches the concurrently growing workers_.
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
            unique_lock lock(this->exec_mtx_);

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
    void DefaultEventLoop<Ex>::Timeout(const ExecutorID &eid, const int64_t tick, const TimerID tid) {
        using namespace detail;

        // Non-positive ticks are dispatched directly by DefaultExecutor::Timeout.
        if (tick <= 0 || stop_source_.stop_requested())
            return;

        const auto delta = static_cast<uint32_t>(std::min<int64_t>(tick, std::numeric_limits<int32_t>::max()));

        // Insertions before Start are anchored when the timer thread begins at time_ == 0.
        // unique_lock lock(timer_mtx_);
        // this->EmplaceTimer(TimerNode{
        //     .executor_id = eid,
        //     .timer_id = tid,
        //     .expired = cur_time_ + delta
        // });

        TimerNode timer{
            .executor_id = eid,
            .timer_id = tid,
            .expired = cur_time_ + delta
        };

        unique_lock lock(timer_mtx_);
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
    bool DefaultEventLoop<Ex>::EnqueueExecutor(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultExecutorFlag;

        // Global shutdown is responsible for scheduling cleanup of registered executors.
        if (stop_source_.stop_requested())
            return false;

        {
            // Protect the primary queue and close the gap after the initial state check.
            unique_lock lock(mtx_);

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
                unique_lock lock(mtx_);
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

            const bool drained = exec->Process(weight);

            // Preserve Initialed/Terminated while releasing Running and capturing Dirty/Terminated together.
            // Earlier submissions/shutdowns are handled here; later callers observe no Running owner.
            unique_lock lock(mtx_);

            const auto previous = exec->state_.fetch_and(~(static_cast<unsigned>(DefaultExecutorFlag::kRunning) | static_cast<unsigned>(DefaultExecutorFlag::kDirty)), std::memory_order_acq_rel);
            if (!drained || (previous & (static_cast<unsigned>(DefaultExecutorFlag::kDirty) | static_cast<unsigned>(DefaultExecutorFlag::kTerminated))) || !IsRunning()) {
                // Give terminated executors one final queue turn before disposal.
                // Publish directly under the lock so global shutdown cannot reject this cleanup node.
                pending_.push_back(std::move(exec));
                pending_.back()->queued_ = true;
                lock.unlock();

                SPDLOG_TRACE("EventLoop[{}] enqueue executor[{}] in loop",
                    this->GetEventLoopID(),
                    exec->GetExecutorID().index
                );

                cv_.notify_one();
            }
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::TimerLooping(const stop_token &token) {
        using std::chrono::steady_clock;
        using detail::kTimerTick;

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
                unique_lock lock(timer_mtx_);

                // Sleep to the next tick boundary; only a stop request wakes it early.
                // The wait releases timer_mtx_ so producers can insert meanwhile.
                timer_cv_.wait_until(lock, token, last + kTimerTick, [] { return false; });
            }

            if (token.stop_requested())
                break;

            const auto base = last;
            const auto diff = (steady_clock::now() - base) / kTimerTick;
            last += diff * kTimerTick;

            for (int64_t idx = 0; idx < diff; idx++) {
                this->ShiftTimers();

                {
                    unique_lock lock(timer_mtx_);
                    auto &slot = near_[cur_time_ & detail::kTimerNearMask];
                    if (slot.empty())
                        return;

                    expired.insert(expired.end(), std::make_move_iterator(slot.begin()), std::make_move_iterator(slot.end()));
                    slot.clear();
                }

                if (!expired.empty()) {
                    const auto tick = base + (idx + 1) * kTimerTick;

                    targets.reserve(expired.size());
                    {
                        std::shared_lock lock(this->exec_mtx_);
                        for (size_t index = 0; index < expired.size(); index++) {
                            if (const auto it = this->exec_map_.find(expired[index].executor_id); it != this->exec_map_.end()) {
                                targets[index] = it->second;
                            }
                        }
                    }

                    for (size_t index = 0; index < expired.size(); index++) {
                        const auto &exec = targets[index];

                        if (exec == nullptr || !exec->IsRunning() || !exec->timeout_cb_)
                            continue;

                        ExecutableType elem = std::invoke(exec->timeout_cb_, expired[index].timer_id, tick);
                        exec->Execute(std::move(elem));
                    }

                    expired.clear();
                    targets.clear();
                }
            }

            // TODO: Per-wake-up housekeeping belongs here, outside timer_mtx_.
            //       Check a volatile sig_atomic_t flag set by a signal handler and act on it,
            //       e.g. reload config on SIGHUP or call ShutdownGracefully() on SIGTERM.
        }

        SPDLOG_INFO("EventLoop[{}] timer exits", this->GetEventLoopID());
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::EmplaceTimer(TimerNode &&timer) {
        using namespace detail;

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
    void DefaultEventLoop<Ex>::MoveTimerList(const int level, const uint32_t idx) {
        vector<TimerNode> list;
        list.swap(levels_[level][idx]);

        for (auto &timer : list) {
            this->EmplaceTimer(std::move(timer));
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::ShiftTimers() {
        using namespace detail;

        const uint32_t ct = ++cur_time_;

        // The 32-bit tick counter wrapped around.
        if (ct == 0) {
            unique_lock lock(timer_mtx_);

            vector<TimerNode> list;
            list.swap(levels_[3][0]);

            for (auto &timer : list) {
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
            return;
        }

        uint32_t mask = kTimerNearSize;
        uint32_t time = ct >> kTimerNearShift;
        int level = 0;

        while ((ct & (mask - 1)) == 0) {
            if (const uint32_t idx = time & kTimerLevelMask; idx != 0) {
                unique_lock lock(timer_mtx_);
                vector<TimerNode> list;
                list.swap(levels_[level][idx]);

                for (auto &timer : list) {
                    const uint32_t expire = timer.expired;
                    if ((expire | kTimerNearMask) == (cur_time_ | kTimerNearMask)) {
                        near_[expire & kTimerNearMask].push_back(std::move(timer));
                        return;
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

    template<class Ex>
    void DefaultEventLoop<Ex>::CollectTimers(vector<TimerNode> &out) {
        auto &slot = near_[cur_time_ & detail::kTimerNearMask];
        if (slot.empty())
            return;

        // The lock is held throughout, so one drain suffices; clear() keeps the slot capacity.
        out.insert(out.end(), std::make_move_iterator(slot.begin()), std::make_move_iterator(slot.end()));
        slot.clear();
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::DispatchTimers(const vector<TimerNode> &expired, const std::chrono::steady_clock::time_point now) {
        // Resolve the whole batch under one registry lock, then submit without it.
        vector<shared_ptr<ExecutorType>> targets(expired.size());
        {
            std::shared_lock lock(this->exec_mtx_);
            for (size_t idx = 0; idx < expired.size(); idx++) {
                if (const auto it = this->exec_map_.find(expired[idx].executor_id); it != this->exec_map_.end()) {
                    targets[idx] = it->second;
                }
            }
        }

        for (size_t idx = 0; idx < expired.size(); idx++) {
            const auto &exec = targets[idx];

            // Timers of removed, stopped or callback-less executors are dropped.
            if (exec == nullptr || !exec->IsRunning() || !exec->timeout_cb_)
                continue;

            // timeout_cb_ runs on the timer thread and may race the tick <= 0 path on a worker,
            // so it must be a stateless factory configured before Start.
            ExecutableType elem = std::invoke(exec->timeout_cb_, expired[idx].timer_id, now);
            exec->Execute(std::move(elem));
        }
    }
}
