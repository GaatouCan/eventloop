#pragma once

#include "AbstractEventLoop.h"
#include "DefaultExecutor.h"
// #include "SignalWatcher.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <condition_variable>
#include <deque>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>

#include <absl/cleanup/cleanup.h>
#include <absl/container/flat_hash_map.h>
#include <spdlog/fmt/std.h>


namespace uranus::eventloop {

    namespace detail {
        // 约一半工作线程使用批次除数 1，其余分别使用 2 和 4。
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

        // 每刻度 10 毫秒，包含 256 个近端槽和四层各 64 个远端槽。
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
    using std::weak_ptr;
    using std::atomic_flag;
    using std::stop_source;
    using std::stop_token;
    using std::atomic_uint32_t;
    using std::make_shared;
    using absl::flat_hash_map;
    
    template<class Ex>
    class DefaultEventLoop : public AbstractEventLoop<DefaultExecutor<Ex>> {

        template<class E>
        friend class DefaultExecutor;

    public:
        using ExecutableType = kClearType<Ex>;
        using ExecutorType = DefaultExecutor<ExecutableType>;

    private:
        struct TimerNode final {
            weak_ptr<ExecutorType> exec;
            int64_t tid = -1;
            uint32_t expired = 0;
        };

    public:
        DefaultEventLoop();
        ~DefaultEventLoop() override;

        void run(int num) override;
        void start(int num) override;
        void shutdownGracefully() override;

        [[nodiscard]] bool isRunning() const override;

    protected:
        void emplace(const shared_ptr<ExecutorType> &exec) override;

        uint32_t getCurrentTick() const override;
        void expiresAfter(const shared_ptr<Executor<ExecutableType>> &exec, int64_t tick, int64_t tid) override;
        void expiresAt(const shared_ptr<Executor<ExecutableType>> &exec, int64_t tick, int64_t tid) override;

        // void OnConsoleSignal(const std::set<int> &signals, ConsolSignalHandler &&handler) override;

    private:
        bool enqueue(const shared_ptr<ExecutorType> &exec);

        void workerLoop(const stop_token& token, int weight);
        void timeoutLoop(const stop_token &token);

    protected:
        vector<jthread> workers_;
        jthread timer_th_;

    private:
        inline static thread_local ExecutorType *kCurrentExecutor = nullptr;

        // 保护一级队列、入队标记与执行权交接，同时串行化启动和停机。
        mutex mtx_;
        condition_variable_any cv_;
        deque<shared_ptr<ExecutorType>> pending_;

        // 一次性启动标记，最终检查和置位必须持有一级队列锁。
        atomic_flag initialed_;
        stop_source stop_source_;

#pragma region Timer definations
        // 保护当前刻度和时间轮槽位；调用任务工厂前必须释放此锁。
        mutable shared_mutex timer_mtx_;
        condition_variable_any timer_cv_;

        uint32_t cur_time_;
        array<vector<TimerNode>, detail::kTimerNearSize> near_;
        array<array<vector<TimerNode>, detail::kTimerLevelSize>, 4> levels_;
#pragma endregion

        // flat_hash_map<int, size_t> signal_map_;
        // vector<ConsolSignalHandler> ctrl_cb_;
        // int last_signal_;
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
        // 析构前必须显式请求停机；此处只等待工作线程退出，不代替停机请求。
        // 必须由外部线程析构，避免工作线程等待自身。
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
        // if (!signal_map_.empty()) {
        //     SignalWatcher::Instance()->CleanCurrentSignal();
        // }
#endif
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::run(const int num) {
        if (initialed_.test(std::memory_order_acquire))
            return;

        assert(num > 0);

        const auto weight = detail::CalculateWorkerWeight(num);

        {
            // 启动标记置位和线程创建必须处于同一临界区，停机不能插入两者之间。
            lock_guard lock{mtx_};

            // 原子取得唯一启动资格，重复调用不能再次创建线程。
            if (initialed_.test_and_set(std::memory_order_acq_rel))
                return;

            timer_th_ = jthread([this](const stop_token &token) {
                this->timeoutLoop(token);
            });

            if (num > 1) {
                workers_.reserve(num - 1);
                for (int idx = 0; idx < num - 1; idx++) {
                    workers_.emplace_back([this, weight = weight[idx]](const stop_token &token) {
                        this->workerLoop(token, weight);
                    });
                }
            }
        }

        // 调用线程不属于线程容器，使用全局停止令牌，并在释放队列锁后进入调度。
        this->workerLoop(stop_source_.get_token(), weight[num - 1]);
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::start(const int num) {
        if (initialed_.test(std::memory_order_acquire))
            return;

        if (num < 1)
            throw std::runtime_error("Number of workers must be greater than 0.");

        const auto weight = detail::CalculateWorkerWeight(num);

        // 与停机串行，启动资格确认和线程创建不可拆分。
        lock_guard lock{mtx_};

        // 原子取得唯一启动资格，重复调用不能再次创建线程。
        if (initialed_.test_and_set(std::memory_order_acq_rel))
            return;

        timer_th_ = jthread([this](const stop_token &token) {
            this->timeoutLoop(token);
        });

        workers_.reserve(num);
        for (int idx = 0; idx < num; idx++) {
            workers_.emplace_back([this, weight = weight[idx]](const stop_token &token) {
                this->workerLoop(token, weight);
            });
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::shutdownGracefully() {
        using detail::DefaultExecutorFlag;

        {
            // 固定加锁顺序为一级队列锁、注册表锁，与入队和执行权交接串行。
            lock_guard lock{mtx_};

            if (!initialed_.test(std::memory_order_acquire)) {
                assert(false && "Shutdown requires a started event loop.");
                return;
            }

            SPDLOG_INFO("EventLoop[{:p}] is shutting down", static_cast<const void *>(this));

            // 持锁关闭提交入口并请求停止；被唤醒的线程取得锁前，必须准备好清理节点。
            if (!stop_source_.request_stop())
                return;

            // 全局令牌唤醒调用 run 的线程，其余工作线程使用各自的停止令牌。
            for (auto &val : workers_) {
                val.request_stop();
            }

            // 中断计时等待，尚未到期的定时任务不再派发。
            timer_th_.request_stop();

            {
                // 注册也在此锁内检查停机，扫描覆盖所有已提交注册的执行器。
                lock_guard exec_lock{this->exec_mtx_};
                for (const auto &[id, exec]: this->executors_) {
                    // 只追加终止位，保留并发提交的脏标记和工作线程的执行权。
                    const auto previous = exec->state_.fetch_or(static_cast<unsigned>(DefaultExecutorFlag::kTerminated), std::memory_order_acq_rel);
                    // 已排队的复用原节点；正在执行的由所属线程在批次结束后补清理节点。
                    if (!exec->queued_ && !(previous & static_cast<unsigned>(DefaultExecutorFlag::kRunning))) {
                        pending_.push_back(exec);
                        pending_.back()->queued_ = true;
                    }
                }
            }
        }
    }

    template<class Ex>
    bool DefaultEventLoop<Ex>::isRunning() const {
        return initialed_.test(std::memory_order_acquire) && !stop_source_.stop_requested();
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::emplace(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultExecutorFlag;

        unsigned previous;
        {
            // 注册提交与停机扫描共用注册表锁，使二者形成明确的先后顺序。
            lock_guard lock{this->exec_mtx_};

            // 停机扫描之后的注册必须拒绝；检查通过后，停机扫描会等待本次注册完成。
            if (stop_source_.stop_requested()) {
                return;
            }

            previous = exec->state_.load(std::memory_order_acquire);
            if (previous & (static_cast<unsigned>(DefaultExecutorFlag::kInitialed) | static_cast<unsigned>(DefaultExecutorFlag::kTerminated))) {
                return;
            }

            // 按标识去重，重复注册不能覆盖已有执行器。
            const auto [it, inserted] = this->executors_.try_emplace(exec->id(), exec);
            if (!inserted) {
                return;
            }

            // 比较失败会更新旧值，重试时保留并发置入的脏标记，不能覆盖终止状态。
            // 成功发布初始化位后，工作线程通过获取语义读取启动前完成的配置。
            while (!exec->state_.compare_exchange_weak(previous,
                previous | static_cast<unsigned>(DefaultExecutorFlag::kInitialed),
                std::memory_order_acq_rel,
                std::memory_order_acquire)
            ) {
                if (previous & static_cast<unsigned>(DefaultExecutorFlag::kTerminated)) {
                    // 注册尚未向锁外提交，终止先发生时撤销记录，不安排清理。
                    this->executors_.erase(it);
                    return;
                }
            }

            SPDLOG_INFO("EventLoop[{:p}] add executor[{:p}]",
                static_cast<const void *>(this),
                static_cast<const void *>(exec.get())
            );
        }

        // 必须先释放注册表锁再申请一级队列锁，避免与停机的加锁顺序相反。
        // 注册前已有任务由此处安排，注册后的提交者看到初始化位后自行请求调度。
        if (previous & static_cast<unsigned>(DefaultExecutorFlag::kDirty)) {
            this->enqueue(exec);
        }
    }

    template<class Ex>
    uint32_t DefaultEventLoop<Ex>::getCurrentTick() const {
        shared_lock lock{timer_mtx_};
        return cur_time_;
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::expiresAfter(
        const shared_ptr<Executor<ExecutableType>> &exec,
        const int64_t tick,
        const int64_t tid
    ) {
        using namespace detail;

        if (tick <= 0 || stop_source_.stop_requested())
            return;

        const auto target = std::dynamic_pointer_cast<ExecutorType>(exec);
        if (target == nullptr)
            return;

        const auto delta = static_cast<uint32_t>(std::min<int64_t>(tick, std::numeric_limits<int32_t>::max()));

        // 在同一临界区读取刻度并选槽，避免时间轮推进后任务被放入错误槽位。
        // 启动前当前刻度为零，计时线程启动后才开始推进。
        lock_guard lock{timer_mtx_};

        TimerNode timer{
            .exec = target,
            .tid = tid,
            .expired = cur_time_ + delta
        };

        const uint32_t expire = timer.expired;

        // 同属当前近端区间时按低位直接入槽，否则选择能容纳到期刻度的远端层。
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
    void DefaultEventLoop<Ex>::expiresAt(
        const shared_ptr<Executor<ExecutableType>> &exec,
        const int64_t tick,
        const int64_t tid
    ) {
        using namespace detail;

        if (tick <= 0 || stop_source_.stop_requested())
            return;

        const auto target = std::dynamic_pointer_cast<ExecutorType>(exec);
        if (target == nullptr)
            return;

        // 到期判断与选槽使用同一份当前刻度，不能让计时线程在两者之间推进。
        unique_lock lock{timer_mtx_};

        if (tick <= static_cast<int64_t>(cur_time_)) {
            const uint32_t cur = cur_time_;
            // 任务工厂可能重入事件循环，调用前必须释放时间轮锁。
            lock.unlock();

            ExecutableType elem = std::invoke(target->timeout_cb_, tid, cur);
            target->execute(std::move(elem));
            return;
        }

        const auto delta = static_cast<uint32_t>(std::min<int64_t>(tick - static_cast<int64_t>(cur_time_), std::numeric_limits<int32_t>::max()));

        TimerNode timer{
            .exec = target,
            .tid = tid,
            .expired = cur_time_ + delta
        };

        const uint32_t expire = timer.expired;

        // 同属当前近端区间时按低位直接入槽，否则选择能容纳到期刻度的远端层。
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

    // template<class Ex>
    // void DefaultEventLoop<Ex>::OnConsoleSignal(const std::set<int> &signals, ConsolSignalHandler &&handler) {
    //     if (initialed_.test(std::memory_order_acquire)) {
    //         assert(false && "Signal handler must be registered before the event loop starts.");
    //         SPDLOG_WARN("EventLoop[{:p}] ignore signal handler registered after startup", static_cast<const void *>(this));
    //         return;
    //     }
    //
    //     if (!handler) {
    //         SPDLOG_WARN("EventLoop[{:p}] ignore empty signal handler", static_cast<const void *>(this));
    //         return;
    //     }
    //
    //     const auto idx = ctrl_cb_.size();
    //     ctrl_cb_.emplace_back(std::move(handler));
    //
    //     for (const auto &sig : signals) {
    //         if (const auto it = signal_map_.find(sig); it != signal_map_.end()) {
    //             // 重复注册：路由到最新 handler，旧的保留在 ctrl_cb_ 中不回收。
    //             SPDLOG_WARN(
    //                 "EventLoop[{:p}] listen signal[{}] repeated, handler[{}] replaces handler[{}]",
    //                 static_cast<const void *>(this), sig, idx, it->second);
    //             it->second = idx;
    //             continue;
    //         }
    //         signal_map_.emplace(sig, idx);
    //     }
    // }

    template<class Ex>
    bool DefaultEventLoop<Ex>::enqueue(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultExecutorFlag;

        // 停机后由统一扫描或当前工作线程安排清理，不再接受外部调度请求。
        if (stop_source_.stop_requested())
            return false;

        {
            // 锁内再次检查停机，封闭入口检查到实际入队之间的竞争窗口。
            lock_guard lock{mtx_};

            if (stop_source_.stop_requested()) {
                return false;
            }

            // 入队判断、入队标记和执行权交接共用此锁，避免重复排队或被并发领取。
            // 未初始化的只缓存任务；已在队列中或已由工作线程接管的不能再次入队。
            const auto exec_state = exec->state_.load(std::memory_order_acquire);
            if (!(exec_state & static_cast<unsigned>(DefaultExecutorFlag::kInitialed)) ||
                exec->queued_ || (exec_state & static_cast<unsigned>(DefaultExecutorFlag::kRunning))
            ) {
                return false;
            }

            // 队列节点与入队标记在锁内一起发布，其他线程不能看到中间状态。
            pending_.push_back(exec);
            exec->queued_ = true;

            SPDLOG_TRACE("EventLoop[{:p}] enqueue executor[{:p}]",
                static_cast<const void *>(this),
                static_cast<const void *>(exec.get())
            );
        }

        // 节点发布并释放队列锁后再唤醒一个工作线程。
        cv_.notify_one();
        return true;
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::workerLoop(const stop_token &token, int weight) {
        using detail::DefaultExecutorFlag;

        SPDLOG_INFO("EventLoop[{:p}] worker runs with weight[{}] in thread[{}]",
            static_cast<const void *>(this),
            weight, std::this_thread::get_id()
        );

        while (true) {
            shared_ptr<ExecutorType> exec;

            {
                // 出队、清除入队标记和领取执行权必须在同一临界区完成。
                unique_lock lock{mtx_};
                // 停止令牌只负责唤醒；仍有清理节点时继续处理，队列排空后才退出。
                cv_.wait(lock, token, [this] {
                    return !pending_.empty();
                });

                if (pending_.empty())
                    break;

                exec = std::move(pending_.front());
                pending_.pop_front();
                exec->queued_ = false;

                // 原子置执行位并清除旧脏标记，获取此前发布的任务，保留初始化位和终止位。
                // 生产者可并发置脏或终止，比较失败后必须基于最新状态重试。
                auto expected = exec->state_.load(std::memory_order_relaxed);
                while (!exec->state_.compare_exchange_weak(expected,
                    (expected & ~static_cast<unsigned>(DefaultExecutorFlag::kDirty)) |
                        static_cast<unsigned>(DefaultExecutorFlag::kRunning),
                    std::memory_order_acq_rel,
                    std::memory_order_acquire)
                ) {
                }
            }

            // 批次开始前已停机则直接清理；清理期间保留执行位，阻止迟到的入队请求。
            if (!exec->isRunning()) {
                this->remove(exec);
                continue;
            }

            SPDLOG_TRACE("EventLoop[{:p}] dequeue executor[{:p}] and process it",
                static_cast<const void *>(this),
                static_cast<const void *>(exec.get())
            );

            bool drained;

            {
                // 临时记录执行上下文，嵌套运行其他事件循环后恢复外层执行器。
                auto *previous = std::exchange(kCurrentExecutor, exec.get());
                absl::Cleanup clean_up = [previous] {
                    kCurrentExecutor = previous;
                };

                drained = exec->process(weight);
            }

            bool requeued = false;

            // 释放执行权时一次性取回并清除脏标记，保留初始化位和终止位。
            // 此前提交由本线程补排队，此后提交看到执行位已清除后自行请求入队。
            {
                lock_guard lock(mtx_);

                const auto previous = exec->state_.fetch_and(~(static_cast<unsigned>(DefaultExecutorFlag::kRunning) | static_cast<unsigned>(DefaultExecutorFlag::kDirty)), std::memory_order_acq_rel);
                if (!drained || (previous & (static_cast<unsigned>(DefaultExecutorFlag::kDirty) | static_cast<unsigned>(DefaultExecutorFlag::kTerminated))) || !isRunning()) {
                    // 批次取满、出现新提交或请求停机时继续排队，终止节点在下一轮转入清理。
                    // 必须在锁内直接发布，不能经过会拒绝停机请求的外部入队入口。
                    SPDLOG_TRACE("EventLoop[{:p}] enqueue executor[{:p}] in loop",
                        static_cast<const void *>(this),
                        static_cast<const void *>(exec.get())
                    );

                    pending_.push_back(std::move(exec));
                    pending_.back()->queued_ = true;
                    requeued = true;
                }
            }

            // 仅实际重新入队时在锁外唤醒，避免未入队时的无效通知和醒后立即争锁。
            if (requeued) {
                cv_.notify_one();
            }
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::timeoutLoop(const stop_token &token) {
        using std::chrono::steady_clock;
        using namespace detail;

        SPDLOG_INFO("EventLoop[{:p}] timer runs in thread[{}]",
            static_cast<const void *>(this),
            std::this_thread::get_id()
        );

        // 以单调时钟累计整刻度推进，避免每轮重新计时造成漂移。
        auto last = steady_clock::now();

        vector<TimerNode> expired;

        while (!token.stop_requested() && !stop_source_.stop_requested()) {
            {
                unique_lock lock{timer_mtx_};

                // 等待时释放时间轮锁，允许插入定时任务；停止令牌可立即中断等待。
                timer_cv_.wait_until(lock, token, last + kTimerTick, []{ return false; });
            }

            if (token.stop_requested())
                break;

            // const auto sig = SignalWatcher::Instance()->GetCurrentSignal();
            // if (sig == 0) {
            //     // 粘滞信号已被 CleanCurrentSignal 清除，重新武装，允许同一信号再次触发。
            //     last_signal_ = 0;
            // } else if (sig != last_signal_) {
            //     last_signal_ = sig;
            //     if (const auto it = signal_map_.find(sig); it != signal_map_.end()) {
            //         std::invoke(ctrl_cb_[it->second], this);
            //     }
            // }

            // 补齐实际流逝的全部刻度，避免线程调度延迟导致跳过到期槽。
            const auto base = last;
            const auto diff = (steady_clock::now() - base) / kTimerTick;
            last += diff * kTimerTick;

            for (int64_t step = 0; step < diff; step++) {
                if (token.stop_requested())
                    break;

                {
                    lock_guard lock{timer_mtx_};

                    // 推进刻度、级联和摘取到期槽与插入任务共用此锁。
                    // 当前刻度回绕为零时，先重新分配最高层零号槽中的任务。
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

                        // 低位槽索引归零时向高层级联，将临近到期的任务重新分配到低层。
                        // 级联到最高层时，非零刻度的该层索引必不为零，不会继续访问第五层。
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

                    // 到期缓冲在每轮处理后已清空，交换整个槽使锁内只需转移缓冲区。
                    auto &slot = near_[cur_time_ & kTimerNearMask];
                    expired.swap(slot);
                }

                // 锁外提升弱引用并构造任务，避免任务工厂重入时死锁。
                // 时间轮不持有执行器强引用，已销毁或停机的执行器直接跳过。
                if (!expired.empty()) {
                    for (const auto &timer : expired) {
                        const auto exec = timer.exec.lock();

                        if (exec == nullptr || !exec->isRunning() || !exec->timeout_cb_)
                            continue;

                        ExecutableType elem = std::invoke(exec->timeout_cb_, timer.tid, timer.expired);
                        exec->execute(std::move(elem));
                    }

                    // 释放本轮弱引用，并保持下次换槽时到期缓冲为空。
                    expired.clear();
                }
            }
        }

        SPDLOG_INFO("EventLoop[{:p}] timer exits", static_cast<const void *>(this));
    }
}
