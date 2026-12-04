#pragma once

#include "eventloop/AbstractEventLoop.h"
#include "eventloop/DefaultExecutor.h"

#include <array>
#include <atomic>
#include <cassert>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>

#include <absl/cleanup/cleanup.h>
#include <absl/container/flat_hash_map.h>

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
        void shutdownGracefully() override;

        [[nodiscard]] bool isRunning() const override;
        [[nodiscard]] bool isTerminated() const override;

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

#pragma region Timeout & repeated tick definations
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

#include "eventloop/internal/DefaultEventloop.inl"
