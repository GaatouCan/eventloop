#pragma once

#include "AbstractExecutor.h"

#include <cstddef>
#include <common/ConcurrentQueue.h>

namespace uranus::eventloop {

    namespace detail {
        enum class DefaultExecutorFlag: unsigned {
            // 已提交注册，移出注册表后仍保留。
            kInitialed  = 1u << 0,
            // 工作线程持有执行或清理权，清理接管后不再清除。
            kRunning    = 1u << 1,
            // 记录任务发布并触发调度交接，不表示队列长度。
            kDirty      = 1u << 2,
            // 不可逆的终止请求，可先于注册设置。
            kTerminated = 1u << 3,
        };
    }

    using moodycamel::ConcurrentQueue;

    template<class E>
    class DefaultEventLoop;

    // 二级队列接收任务，一级队列只调度执行器；提交者必须在调用期间持有执行器强引用。
    template<class Ex>
    class alignas(std::hardware_destructive_interference_size)
    DefaultExecutor : public AbstractExecutor<Ex> {

        template<class E>
        friend class DefaultEventLoop;

        template<ExecutorType E>
        friend class AbstractEventLoop;

    public:
        using ExecutableType = kClearType<Ex>;
        using EventLoopType = EventLoop<ExecutableType>;
        using TimeoutCallback = Executor<Ex>::TimeoutCallback;

        DefaultExecutor() = delete;

        explicit DefaultExecutor(EventLoopType *loop, const ExecutorID &id);
        ~DefaultExecutor() override;

        // 启动前由创建者持有强引用并完成配置，注册成功后事件循环接管持有。
        void start() override;

        // 只请求终止，不等待清理；尚未注册时终止则不进入调度。
        void shutdown() override;

        [[nodiscard]] bool isRunning() const override;
        [[nodiscard]] bool isTerminated() const override;
        [[nodiscard]] bool runInThread() const override;

        // 注册前只缓存任务；注册后仅在执行器和事件循环均未停机时接收任务。
        void execute(ExecutableType &&elem) override;

        void expiresAfter(int64_t tick, int64_t id) override;
        void expiresAt(int64_t tick, int64_t id) override;

        uint32_t getCurrentTick() const override;

    protected:
        [[nodiscard]] DefaultEventLoop<Ex> *getDefaultEventLoop() const;

        void onTimeout(TimeoutCallback &&func) override;

        // 每批最多取 kMaxBatchSize 个任务，已取出的整批任务执行完后再响应停机。
        // 返回真仅表示本次出队未取满，是否挂起仍需结合原子脏标记判断。
        bool process(int weight) override;

        // 由持有执行权的工作线程在注销后调用，不等待已进入提交路径的生产者。
        void dispose() override;

    private:

        static constexpr std::size_t kMaxBatchSize = 64;

        // 只在一级队列锁内读写，出队时与执行位一起完成所有权交接。
        bool queued_ = false;

        // 生命周期与任务发布共享原子状态，初始化位和终止位一旦设置便不再清除。
        atomic<unsigned> state_;
        ConcurrentQueue<ExecutableType> queue_;

        // 可由不同工作线程接续使用，但执行与清理必须串行，不能并发复用。
        moodycamel::ConsumerToken consumerToken_;

        // 启动前必须设置，启动后不再修改；工厂可能在调用线程或计时线程执行。
        TimeoutCallback timeoutCallback_;
    };
}
