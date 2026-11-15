#pragma once

#include "AbstractEventLoop.h"
#include "DefaultExecutor.h"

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
#include <queue>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>

#include <absl/cleanup/cleanup.h>
#include <absl/container/flat_hash_map.h>
#include <spdlog/fmt/std.h>

#if defined(_WIN32) || defined(_WIN64)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <csignal>
#include <Windows.h>
#elif defined(__linux__) || defined(__APPLE__)
#include <cerrno>
#include <pthread.h>
#include <signal.h>
#endif


namespace uranus::eventloop {

    namespace detail {
        // 约一半工作线程使用批次除数 1，其余分别使用 2 和 4。
        inline std::vector<int> calculateWorkerWeight(const int num) {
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

#if defined(_WIN32) || defined(_WIN64)
        // 只转换有明确对应关系的事件，无法转换时返回 MAXDWORD。
        constexpr DWORD SignalToCtrlType(int sig) {
            switch (sig) {
                case SIGINT: return CTRL_C_EVENT;
#ifdef SIGBREAK
                case SIGBREAK: return CTRL_BREAK_EVENT;
#endif
                default: return MAXDWORD;
            }
        }

        // SIGTERM 与控制台关闭、注销、关机事件没有一一对应关系，无法转换时返回 0。
        constexpr int CtrlTypeToSignal(DWORD type) {
            switch (type) {
                case CTRL_C_EVENT: return SIGINT;
#ifdef SIGBREAK
                case CTRL_BREAK_EVENT: return SIGBREAK;
#endif
                default: return 0;
            }
        }
#endif
    }

    using std::mutex;
    using std::shared_mutex;
    using std::condition_variable_any;
    using std::deque;
    using std::array;
    using std::vector;
    using std::jthread;
    using std::atomic_flag;
    using std::stop_source;
    using std::stop_token;
    using std::atomic_uint32_t;
    using std::priority_queue;
    using absl::flat_hash_map;
    
    template<class Ex>
    class DefaultEventLoop : public AbstractEventLoop<DefaultExecutor<Ex>> {

        template<class>
        friend class DefaultExecutor;

    public:
        using ExecutableType = kClearType<Ex>;
        using ExecutorType = DefaultExecutor<ExecutableType>;

    private:
        struct TimeoutNode final {
            ExecutorID eid = kInvalidExecutorID;
            int64_t tid = -1;
            uint32_t expired = 0;
        };

        struct RepeatedTickNode final {
            uint32_t tick = 0;
            ExecutorID eid = kInvalidExecutorID;

            auto operator<=>(const RepeatedTickNode &rhs) const;
        };

    public:
        DefaultEventLoop();
        ~DefaultEventLoop() override;

        void run(int num) override;
        // void start(int num) override;
        void shutdownGracefully() override;

        [[nodiscard]] bool isRunning() const override;

        void onSignal(const set<int> &signals, AnyInvocable<void()> &&cb) override;

    protected:
        void emplace(const shared_ptr<ExecutorType> &exec) override;

        uint32_t getCurrentTick() const override;
        void expiresAfter(const ExecutorID &eid, int64_t tick, int64_t tid) override;
        void expiresAt(const ExecutorID &eid, int64_t tick, int64_t tid) override;

    private:
        bool enqueue(const shared_ptr<ExecutorType> &exec);

        void workerLoop(const stop_token& token, int weight);
        void timeoutLoop(const stop_token &token);

#if defined(_WIN32) || defined(_WIN64)
        static BOOL WINAPI CtrlHandler(DWORD type);
#endif

    protected:
        vector<jthread> workers_;
        jthread timeoutThread_;

    private:
        inline static thread_local ExecutorType *kCurrentExecutor = nullptr;

        // 保护一级队列、入队标记与执行权交接，同时串行化启动和停机。
        mutex dequeMutex_;
        condition_variable_any dequeCondVar_;
        deque<shared_ptr<ExecutorType>> pending_;

        // 一次性启动标记，最终检查和置位必须持有一级队列锁。
        atomic_flag initialed_;
        stop_source stopSource_;

#pragma region Timer definations
        // 保护当前刻度和时间轮槽位；调用任务工厂前必须释放此锁。
        mutable shared_mutex timerMutex_;
        condition_variable_any timerCondVar_;

        uint32_t curTick_;
        array<vector<TimeoutNode>, detail::kTimerNearSize> near_;
        array<array<vector<TimeoutNode>, detail::kTimerLevelSize>, 4> levels_;

        priority_queue<RepeatedTickNode, vector<RepeatedTickNode>, std::greater<RepeatedTickNode>> repeated_;
        priority_queue<RepeatedTickNode, vector<RepeatedTickNode>, std::greater<RepeatedTickNode>> nextRepeated_;
#pragma endregion

#if defined(_WIN32) || defined(_WIN64)
        inline static std::atomic<DWORD> kStopSignal = MAXDWORD;
        inline static HANDLE kStopEvent = nullptr;
        inline static uint32_t kRegisteredSignal = 0;
#else
        uint32_t signals_ = 0;
        pthread_t signalThread_;
#endif

#pragma region signal callback
        flat_hash_map<int, size_t> signalMapping_;
        vector<AnyInvocable<void()>> signalCallback_;
#pragma endregion
    };
}

#include "eventloop/internal/DefaultExecutor.inl"

namespace uranus::eventloop {
    template<class Ex>
    auto DefaultEventLoop<Ex>::RepeatedTickNode::operator<=>(const RepeatedTickNode &rhs) const {
        return this->tick <=> rhs.tick;
    }

    template<class Ex>
    DefaultEventLoop<Ex>::DefaultEventLoop()
        : curTick_(0) {

    }

    template<class Ex>
    DefaultEventLoop<Ex>::~DefaultEventLoop() {
        // 析构前必须显式请求停机；此处只等待工作线程退出，不代替停机请求。
        // 必须由外部线程析构，避免工作线程等待自身。
        timeoutThread_.request_stop();
        if (timeoutThread_.joinable()) {
            timeoutThread_.join();
        }

        for (auto &th: workers_) {
            if (th.joinable()) {
                th.join();
            }
        }

#if defined(_WIN32) || defined(_WIN64)
        SetConsoleCtrlHandler(&DefaultEventLoop::CtrlHandler, FALSE);
#endif
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::run(const int num) {
        if (initialed_.test(memory_order_acquire))
            return;

        assert(num > 0);

        const auto weight = detail::calculateWorkerWeight(num);

#if defined(__linux__) || defined(__APPLE__)
        sigset_t signals;
#endif

        {
            // 启动标记置位和线程创建必须处于同一临界区，停机不能插入两者之间。
            lock_guard lock{dequeMutex_};

            // 原子取得唯一启动资格，重复调用不能再次创建线程。
            if (initialed_.test_and_set(memory_order_acq_rel))
                return;

#if defined(_WIN32) || defined(_WIN64)
            kStopSignal.store(MAXDWORD, memory_order_release);
            kStopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);

            if (kStopEvent == nullptr) {
                const auto error = GetLastError();
                initialed_.clear(memory_order_release);

                SPDLOG_CRITICAL("CreateEventW failed with error {}", error);
                exit(error);
            }

            if (!SetConsoleCtrlHandler(&DefaultEventLoop::CtrlHandler, TRUE)) {
                const auto error = GetLastError();

                CloseHandle(kStopEvent);
                kStopEvent = nullptr;
                initialed_.clear(memory_order_release);

                SPDLOG_CRITICAL("SetConsoleCtrlHandler failed with error {}", error);
                exit(error);
            }
#elif defined(__linux__) || defined(__APPLE__)
            signalThread_ = pthread_self();

            if (sigemptyset(&signals) != 0) {
                const auto error = errno;
                initialed_.clear(memory_order_release);
                SPDLOG_CRITICAL("Signal set initialization failed with error {}", error);
                exit(error);
            }

            for (int sig = 1; sig < 32; sig++) {
                if ((signals_ & (1u << sig)) != 0) {
                    if (sigaddset(&signals, sig) != 0) {
                        const auto error = errno;
                        initialed_.clear(memory_order_release);
                        SPDLOG_CRITICAL("Signal set initialization failed with error {}", error);
                        exit(error);
                    }
                }
            }

            // SIGUSR1 专用于主动停机唤醒，不参与用户回调分派。
            if (sigaddset(&signals, SIGUSR1) != 0) {
                const auto error = errno;
                initialed_.clear(memory_order_release);
                SPDLOG_CRITICAL("Signal set initialization failed with error {}", error);
                exit(error);
            }

            // 创建线程前屏蔽退出信号和内部唤醒信号，新线程继承屏蔽设置。
            // run 之前已存在的线程也必须提前屏蔽这些信号。
            if (const int error = pthread_sigmask(SIG_BLOCK, &signals, nullptr); error != 0) {
                initialed_.clear(memory_order_release);
                SPDLOG_CRITICAL("pthread_sigmask failed with error {}", error);
                exit(error);
            }
#endif

            workers_.reserve(num);
            for (int idx = 0; idx < num; idx++) {
                workers_.emplace_back([this, weight = weight[idx]](const stop_token &token) {
                    this->workerLoop(token, weight);
                });
            }

            timeoutThread_ = jthread([this](const stop_token &token) {
                this->timeoutLoop(token);
            });
        }

#if defined(_WIN32) || defined(_WIN64)
        while (!stopSource_.stop_requested()) {
            const DWORD result = WaitForSingleObject(kStopEvent, INFINITE);
            if (result != WAIT_OBJECT_0) {
                const auto error = GetLastError();
                SPDLOG_CRITICAL("WaitForSingleObject failed with error {}", error);
                exit(error);
            }

            // 先复位通知再取走信号，避免清除随后到达信号的唤醒状态。
            if (!ResetEvent(kStopEvent)) {
                const auto error = GetLastError();
                SPDLOG_CRITICAL("ResetEvent failed with error {}", error);
                exit(error);
            }

            if (stopSource_.stop_requested())
                break;

            const DWORD type = kStopSignal.exchange(MAXDWORD, memory_order_acq_rel);
            if (type == MAXDWORD)
                continue;

            const auto sig = detail::CtrlTypeToSignal(type);
            if (const auto it = signalMapping_.find(sig); it != signalMapping_.end()) {
                if (it->second < signalCallback_.size()) {
                    std::invoke(signalCallback_[it->second]);
                }
            }
        }
#elif defined(__linux__) || defined(__APPLE__)
        // 在队列锁外同步等待，后续回调直接在调用 run 的线程执行。
        while (!stopSource_.stop_requested()) {
            int received = 0;
            if (const int error = sigwait(&signals, &received); error != 0) {
                SPDLOG_CRITICAL("sigwait failed with error {}", error);
                exit(error);
            }

            if (stopSource_.stop_requested())
                break;

            if (received == SIGUSR1)
                continue;

            if (const auto it = signalMapping_.find(received); it != signalMapping_.end()) {
                if (it->second < signalCallback_.size()) {
                    std::invoke(signalCallback_[it->second]);
                }
            }
        }
#endif
    }

    // template<class Ex>
    // void DefaultEventLoop<Ex>::start(const int num) {
    //     if (initialed_.test(memory_order_acquire))
    //         return;
    //
    //     assert(num > 0);
    //
    //     const auto weight = detail::calculateWorkerWeight(num);
    //
    //     {
    //         // 与停机串行，启动资格确认和线程创建不可拆分。
    //         lock_guard lock{dequeMutex_};
    //
    //         // 原子取得唯一启动资格，重复调用不能再次创建线程。
    //         if (initialed_.test_and_set(memory_order_acq_rel))
    //             return;
    //
    //         timeoutThread_ = jthread([this](const stop_token &token) {
    //             this->timeoutLoop(token);
    //         });
    //
    //         workers_.reserve(num);
    //         for (int idx = 0; idx < num; idx++) {
    //             workers_.emplace_back([this, weight = weight[idx]](const stop_token &token) {
    //                 this->workerLoop(token, weight);
    //             });
    //         }
    //     }
    // }

    template<class Ex>
    void DefaultEventLoop<Ex>::shutdownGracefully() {
        using detail::DefaultExecutorFlag;

        {
            // 固定加锁顺序为一级队列锁、注册表锁，与入队和执行权交接串行。
            lock_guard lock{dequeMutex_};

            if (!initialed_.test(memory_order_acquire)) {
                assert(false && "Shutdown requires a started event loop.");
                return;
            }

            SPDLOG_INFO("EventLoop[{}] is shutting down", this->id());

            // 持锁关闭提交入口并请求停止；被唤醒的线程取得锁前，必须准备好清理节点。
            if (!stopSource_.request_stop())
                return;

            // 工作线程使用各自的停止令牌，中断等待后继续处理清理节点。
            for (auto &val : workers_) {
                val.request_stop();
            }

            // 中断计时等待，尚未到期的定时任务不再派发。
            timeoutThread_.request_stop();

            {
                // 注册也在此锁内检查停机，扫描覆盖所有已提交注册的执行器。
                lock_guard exec_lock{this->execMutex_};
                for (const auto &[id, exec]: this->executors_) {
                    // 只追加终止位，保留并发提交的脏标记和工作线程的执行权。
                    const auto previous = exec->state_.fetch_or((unsigned)DefaultExecutorFlag::kTerminated, memory_order_acq_rel);
                    // 已排队的复用原节点；正在执行的由所属线程在批次结束后补清理节点。
                    if (!exec->queued_ && !(previous & (unsigned)DefaultExecutorFlag::kRunning)) {
                        pending_.push_back(exec);
                        pending_.back()->queued_ = true;
                    }
                }
            }
        }

#if defined(_WIN32) || defined(_WIN64)
        // 清理节点准备完成并释放队列锁后，唤醒 run 中的信号等待。
        if (!SetEvent(kStopEvent)) {
            const auto error = GetLastError();
            SPDLOG_CRITICAL("SetEvent failed with error {}", error);
            exit(error);
        }
#elif defined(__linux__) || defined(__APPLE__)
        // 定向通知调用 run 的线程，即使尚未进入 sigwait，信号也会保持待处理。
        if (const int error = pthread_kill(signalThread_, SIGUSR1); error != 0) {
            SPDLOG_CRITICAL("pthread_kill failed with error {}", error);
            exit(error);
        }
#endif
    }

    template<class Ex>
    bool DefaultEventLoop<Ex>::isRunning() const {
        return initialed_.test(memory_order_acquire) && !stopSource_.stop_requested();
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::onSignal(const set<int> &signals, AnyInvocable<void()> &&cb) {
        if (signals.empty())
            return;

        if (cb == nullptr)
            return;

        bool registered = false;
        const size_t idx = signalCallback_.size();

        for (const auto &sig : signals) {
            if (signalMapping_.contains(sig))
                continue;

#if defined(_WIN32) || defined(_WIN64)
            if (sig < 0 || sig >= 32)
                continue;

            const auto winEvent = detail::SignalToCtrlType(sig);
            if (winEvent == MAXDWORD)
                continue;

            kRegisteredSignal |= 1u << winEvent;
#else
            if (sig <= 0 || sig >= 32)
                continue;

            // 保留给内部停机通知，不能被注册为用户回调。
            if (sig == SIGUSR1)
                continue;

            signals_ |= 1u << sig;
#endif
            signalMapping_[sig] = idx;
            registered = true;
        }

        if (registered) {
            signalCallback_.emplace_back(std::move(cb));
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::emplace(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultExecutorFlag;

        unsigned previous;
        {
            // 注册提交与停机扫描共用注册表锁，使二者形成明确的先后顺序。
            lock_guard lock{this->execMutex_};

            // 停机扫描之后的注册必须拒绝；检查通过后，停机扫描会等待本次注册完成。
            if (stopSource_.stop_requested()) {
                return;
            }

            previous = exec->state_.load(memory_order_acquire);
            if (previous & ((unsigned)DefaultExecutorFlag::kInitialed | (unsigned)DefaultExecutorFlag::kTerminated)) {
                return;
            }

            // 按唯一标识写入注册表，保留迭代器用于注册失败时回滚。
            const auto it = this->executors_.insert_or_assign(exec->id(), exec).first;

            // 比较失败会更新旧值，重试时保留并发置入的脏标记，不能覆盖终止状态。
            // 成功发布初始化位后，工作线程通过获取语义读取启动前完成的配置。
            while (!exec->state_.compare_exchange_weak(previous,
                previous | (unsigned)DefaultExecutorFlag::kInitialed,
                memory_order_acq_rel,
                memory_order_acquire)
            ) {
                if (previous & (unsigned)DefaultExecutorFlag::kTerminated) {
                    // 注册尚未向锁外提交，终止先发生时撤销记录，不安排清理。
                    this->executors_.erase(it);
                    return;
                }
            }

            SPDLOG_INFO("EventLoop[{}] add executor[{}]", this->id(), exec->id().index);
        }

        if (exec->repeatedTick_ > 0 && exec->repeatedCallback_ != nullptr) {
            unique_lock lock{this->timerMutex_};
            const auto tick = (int64_t)curTick_ + exec->repeatedTick_;
            RepeatedTickNode node{
                .tick = (uint32_t)tick,
                .eid = exec->id(),
            };

            if (tick > std::numeric_limits<uint32_t>::max()) {
                nextRepeated_.emplace(node);
            } else {
                repeated_.emplace(node);
            }
        }

        // 必须先释放注册表锁再申请一级队列锁，避免与停机的加锁顺序相反。
        // 注册前已有任务由此处安排，注册后的提交者看到初始化位后自行请求调度。
        if (previous & (unsigned)DefaultExecutorFlag::kDirty) {
            this->enqueue(exec);
        }
    }

    template<class Ex>
    uint32_t DefaultEventLoop<Ex>::getCurrentTick() const {
        shared_lock lock{timerMutex_};
        return curTick_;
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::expiresAfter(
        const ExecutorID &eid,
        const int64_t tick,
        const int64_t tid
    ) {
        using namespace detail;

        if (eid.loop != this->id())
            return;

        if (tick <= 0 || stopSource_.stop_requested())
            return;

        const auto delta = static_cast<uint32_t>(std::min<int64_t>(tick, std::numeric_limits<int32_t>::max()));

        // 在同一临界区读取刻度并选槽，避免时间轮推进后任务被放入错误槽位。
        // 启动前当前刻度为零，计时线程启动后才开始推进。
        lock_guard lock{timerMutex_};

        TimeoutNode timer {
            .eid = eid,
            .tid = tid,
            .expired = curTick_ + delta
        };

        const uint32_t expire = timer.expired;

        // 同属当前近端区间时按低位直接入槽，否则选择能容纳到期刻度的远端层。
        if ((expire | kTimerNearMask) == (curTick_ | kTimerNearMask)) {
            near_[expire & kTimerNearMask].push_back(std::move(timer));
            return;
        }

        uint32_t mask = kTimerNearSize << kTimerLevelShift;
        int level = 0;
        for (; level < 3; level++) {
            if ((expire | (mask - 1)) == (curTick_ | (mask - 1)))
                break;
            mask <<= kTimerLevelShift;
        }

        levels_[level][(expire >> (kTimerNearShift + level * kTimerLevelShift)) & kTimerLevelMask].push_back(std::move(timer));
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::expiresAt(
        const ExecutorID &eid,
        const int64_t tick,
        const int64_t tid
    ) {
        using namespace detail;

        if (eid.loop != this->id())
            return;

        if (tick <= 0 || stopSource_.stop_requested())
            return;

        // 到期判断与选槽使用同一份当前刻度，不能让计时线程在两者之间推进。
        unique_lock lock{timerMutex_};

        if (tick <= static_cast<int64_t>(curTick_)) {
            const uint32_t cur = curTick_;
            // 任务工厂可能重入事件循环，调用前必须释放时间轮锁。
            lock.unlock();

            const auto target = this->findExecutor(eid);
            if (target == nullptr)
                return;

            ExecutableType elem = std::invoke(target->timeout_, tid, cur);
            target->execute(std::move(elem));
            return;
        }

        const auto delta = static_cast<uint32_t>(std::min<int64_t>(tick - static_cast<int64_t>(curTick_), std::numeric_limits<int32_t>::max()));

        TimeoutNode timer {
            .eid = eid,
            .tid = tid,
            .expired = curTick_ + delta
        };

        const uint32_t expire = timer.expired;

        // 同属当前近端区间时按低位直接入槽，否则选择能容纳到期刻度的远端层。
        if ((expire | kTimerNearMask) == (curTick_ | kTimerNearMask)) {
            near_[expire & kTimerNearMask].push_back(std::move(timer));
            return;
        }

        uint32_t mask = kTimerNearSize << kTimerLevelShift;
        int level = 0;
        for (; level < 3; level++) {
            if ((expire | (mask - 1)) == (curTick_ | (mask - 1)))
                break;
            mask <<= kTimerLevelShift;
        }

        levels_[level][(expire >> (kTimerNearShift + level * kTimerLevelShift)) & kTimerLevelMask].push_back(std::move(timer));
    }

    template<class Ex>
    bool DefaultEventLoop<Ex>::enqueue(const shared_ptr<ExecutorType> &exec) {
        using detail::DefaultExecutorFlag;

        // 停机后由统一扫描或当前工作线程安排清理，不再接受外部调度请求。
        if (stopSource_.stop_requested())
            return false;

        {
            // 锁内再次检查停机，封闭入口检查到实际入队之间的竞争窗口。
            lock_guard lock{dequeMutex_};

            if (stopSource_.stop_requested()) {
                return false;
            }

            // 入队判断、入队标记和执行权交接共用此锁，避免重复排队或被并发领取。
            // 未初始化的只缓存任务；已在队列中或已由工作线程接管的不能再次入队。
            const auto state = exec->state_.load(memory_order_acquire);
            if (!(state & (unsigned)DefaultExecutorFlag::kInitialed) || exec->queued_ || (state & (unsigned)DefaultExecutorFlag::kRunning)) {
                return false;
            }

            // 队列节点与入队标记在锁内一起发布，其他线程不能看到中间状态。
            pending_.push_back(exec);
            exec->queued_ = true;

            SPDLOG_TRACE("EventLoop[{}] enqueue executor[{}]", this->id(), exec->id().index);
        }

        // 节点发布并释放队列锁后再唤醒一个工作线程。
        dequeCondVar_.notify_one();
        return true;
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::workerLoop(const stop_token &token, int weight) {
        using detail::DefaultExecutorFlag;

        SPDLOG_INFO("EventLoop[{}] worker runs with weight[{}] in thread[{}]", this->id(), weight, std::this_thread::get_id());

        while (true) {
            shared_ptr<ExecutorType> exec;

            {
                // 出队、清除入队标记和领取执行权必须在同一临界区完成。
                unique_lock lock{dequeMutex_};
                // 停止令牌只负责唤醒；仍有清理节点时继续处理，队列排空后才退出。
                dequeCondVar_.wait(lock, token, [this] {
                    return !pending_.empty();
                });

                if (pending_.empty())
                    break;

                exec = std::move(pending_.front());
                pending_.pop_front();
                exec->queued_ = false;

                // 原子置执行位并清除旧脏标记，获取此前发布的任务，保留初始化位和终止位。
                // 生产者可并发置脏或终止，比较失败后必须基于最新状态重试。
                auto expected = exec->state_.load(memory_order_relaxed);
                while (!exec->state_.compare_exchange_weak(expected,
                    (expected & ~(unsigned)DefaultExecutorFlag::kDirty) | (unsigned)DefaultExecutorFlag::kRunning,
                    memory_order_acq_rel,
                    memory_order_acquire)
                ) {
                }
            }

            // 批次开始前已停机则直接清理；清理期间保留执行位，阻止迟到的入队请求。
            if (!exec->isRunning()) {
                this->remove(exec);
                continue;
            }

            SPDLOG_TRACE("EventLoop[{}] dequeue executor[{}] and process it",  this->id(), exec->id().index);

            bool drained;
            bool requeued = false;

            {
                // 临时记录执行上下文，嵌套运行其他事件循环后恢复外层执行器。
                auto *previous = std::exchange(kCurrentExecutor, exec.get());
                absl::Cleanup clean_up = [previous] {
                    kCurrentExecutor = previous;
                };

                drained = exec->process(weight);
            }

            // 释放执行权时一次性取回并清除脏标记，保留初始化位和终止位。
            // 此前提交由本线程补排队，此后提交看到执行位已清除后自行请求入队。
            {
                static constexpr auto kCheckFlag = ~((unsigned)DefaultExecutorFlag::kRunning | (unsigned)DefaultExecutorFlag::kDirty);

                lock_guard lock(dequeMutex_);

                const auto previous = exec->state_.fetch_and(kCheckFlag, memory_order_acq_rel);
                if (!drained || (previous & ((unsigned)DefaultExecutorFlag::kDirty | (unsigned)DefaultExecutorFlag::kTerminated)) || !isRunning()) {
                    // 批次取满、出现新提交或请求停机时继续排队，终止节点在下一轮转入清理。
                    // 必须在锁内直接发布，不能经过会拒绝停机请求的外部入队入口。
                    SPDLOG_TRACE("EventLoop[{}] enqueue executor[{}] in loop", this->id(), exec->id().index);
                    pending_.push_back(std::move(exec));
                    pending_.back()->queued_ = true;
                    requeued = true;
                }
            }

            // 仅实际重新入队时在锁外唤醒，避免未入队时的无效通知和醒后立即争锁。
            if (requeued) {
                dequeCondVar_.notify_one();
            }
        }
    }

    template<class Ex>
    void DefaultEventLoop<Ex>::timeoutLoop(const stop_token &token) {
        using std::chrono::steady_clock;
        using namespace detail;

        SPDLOG_INFO("EventLoop[{}] timer runs in thread[{}]", this->id(), std::this_thread::get_id());

        // 以单调时钟累计整刻度推进，避免每轮重新计时造成漂移。
        auto last = steady_clock::now();

        struct RequeueRepeatedData {
            int64_t next = 0;
            ExecutorID eid = kInvalidExecutorID;
        };

        vector<TimeoutNode> expired;
        vector<RepeatedTickNode> repeated;
        vector<RequeueRepeatedData> requeue;

        while (!token.stop_requested() && !stopSource_.stop_requested()) {
            {
                unique_lock lock{timerMutex_};

                // 等待时释放时间轮锁，允许插入定时任务；停止令牌可立即中断等待。
                timerCondVar_.wait_until(lock, token, last + kTimerTick, []{ return false; });
            }

            if (token.stop_requested())
                break;

            // 补齐实际流逝的全部刻度，避免线程调度延迟导致跳过到期槽。
            const auto base = last;
            const auto diff = (steady_clock::now() - base) / kTimerTick;
            last += diff * kTimerTick;

            for (int64_t step = 0; step < diff; step++) {
                if (token.stop_requested())
                    break;

                {
                    lock_guard lock{timerMutex_};

                    // 推进刻度、级联和摘取到期槽与插入任务共用此锁。
                    // 当前刻度回绕为零时，先重新分配最高层零号槽中的任务。
                    if (const uint32_t ct = ++curTick_; ct == 0) {
                        vector<TimeoutNode> list;
                        list.swap(levels_[3][0]);

                        for (auto &timer : list) {
                            const uint32_t expire = timer.expired;

                            if ((expire | kTimerNearMask) == (curTick_ | kTimerNearMask)) {
                                near_[expire & kTimerNearMask].push_back(std::move(timer));
                                continue;
                            }

                            uint32_t mask = kTimerNearSize << kTimerLevelShift;
                            int level = 0;
                            for (; level < 3; level++) {
                                if ((expire | (mask - 1)) == (curTick_ | (mask - 1)))
                                    break;
                                mask <<= kTimerLevelShift;
                            }

                            levels_[level][(expire >> (kTimerNearShift + level * kTimerLevelShift)) & kTimerLevelMask].push_back(std::move(timer));
                        }

                        // 交换定时触发堆数据
                        repeated_.swap(nextRepeated_);
                    } else {
                        uint32_t mask = kTimerNearSize;
                        uint32_t time = ct >> kTimerNearShift;
                        int level = 0;

                        // 低位槽索引归零时向高层级联，将临近到期的任务重新分配到低层。
                        // 级联到最高层时，非零刻度的该层索引必不为零，不会继续访问第五层。
                        while ((ct & (mask - 1)) == 0) {
                            if (const uint32_t idx = time & kTimerLevelMask; idx != 0) {
                                vector<TimeoutNode> list;
                                list.swap(levels_[level][idx]);

                                for (auto &timer : list) {
                                    const uint32_t expire = timer.expired;

                                    if ((expire | kTimerNearMask) == (curTick_ | kTimerNearMask)) {
                                        near_[expire & kTimerNearMask].push_back(std::move(timer));
                                        continue;
                                    }

                                    uint32_t mk = kTimerNearSize << kTimerLevelShift;
                                    int lv = 0;
                                    for (; lv < 3; lv++) {
                                        if ((expire | (mk - 1)) == (curTick_ | (mk - 1)))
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
                    auto &slot = near_[curTick_ & kTimerNearMask];
                    expired.swap(slot);

                    // 出堆所有到达的定时触发
                    while (!repeated_.empty() && repeated_.top().tick == curTick_) {
                        const auto &node = repeated_.top();
                        repeated.push_back(node);
                        repeated_.pop();
                    }
                }

                // 先批量解析到期执行器，再在注册表锁外构造并提交任务。
                if (!expired.empty()) {
                    struct Result {
                        shared_ptr<ExecutorType> exec;
                        int64_t tid = -1;
                        uint32_t expired = 0;
                    };

                    vector<Result> result;
                    result.reserve(expired.size());

                    {
                        // 一次共享加锁完成本批查找，复制强引用以保证解锁后的对象生命周期。
                        shared_lock lock{this->execMutex_};
                        for (const auto &timer : expired) {
                            const auto it = this->executors_.find(timer.eid);
                            if (it == this->executors_.end()) {
                                continue;
                            }
                            result.push_back({it->second, timer.tid, timer.expired});
                        }
                    }

                    // 回调可能重入事件循环；调用前已释放时间轮锁和注册表锁。
                    for (const auto &res : result) {
                        if (!res.exec->isRunning() || !res.exec->timeout_)
                            continue;

                        ExecutableType elem = std::invoke(res.exec->timeout_, res.tid, res.expired);
                        res.exec->execute(std::move(elem));
                    }

                    // 保持下次交换到期槽时缓冲区为空，强引用随本批结果销毁。
                    expired.clear();
                }

                if (!repeated.empty()) {
                    struct Result {
                        shared_ptr<ExecutorType> exec;
                        uint32_t tick = 0;
                    };

                    vector<Result> result;
                    result.reserve(repeated.size());
                    requeue.reserve(repeated.size());

                    {
                        // 一次共享加锁完成本批查找，复制强引用以保证解锁后的对象生命周期。
                        shared_lock lock{this->execMutex_};
                        for (const auto &temp : repeated) {
                            const auto it = this->executors_.find(temp.eid);
                            if (it == this->executors_.end()) {
                                continue;
                            }
                            result.push_back({it->second, temp.tick});
                        }
                    }

                    for (const auto &res : result) {
                        if (!res.exec->isRunning() || !res.exec->repeatedCallback_)
                            continue;

                        ExecutableType elem = std::invoke(res.exec->repeatedCallback_, res.tick);
                        res.exec->execute(std::move(elem));

                        requeue.emplace_back(RequeueRepeatedData{
                            .next = (int64_t)curTick_ + res.exec->repeatedTick_,
                            .eid = res.exec->id()
                        });
                    }

                    repeated.clear();

                    if (!requeue.empty()) {
                        unique_lock lock{this->timerMutex_};

                        for (const auto &temp: requeue) {
                            RepeatedTickNode node{
                                .tick = (uint32_t)temp.next,
                                .eid = temp.eid
                            };

                            if (temp.next > std::numeric_limits<uint32_t>::max()) {
                                nextRepeated_.emplace(std::move(node));
                            } else {
                                repeated_.emplace(std::move(node));
                            }
                        }

                        requeue.clear();
                    }
                }
            }
        }

        SPDLOG_INFO("EventLoop[{}] timer exits", this->id());
    }

#if defined(_WIN32) || defined(_WIN64)
    template<class Ex>
    BOOL WINAPI DefaultEventLoop<Ex>::CtrlHandler(const DWORD type) {
        if ((kRegisteredSignal & (1u << type)) != 0) {
            kStopSignal.store(type, memory_order_release);
            SetEvent(kStopEvent);
            return TRUE;
        }
        return FALSE;
    }
#endif
}
