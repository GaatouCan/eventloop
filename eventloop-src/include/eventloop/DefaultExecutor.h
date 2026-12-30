#pragma once

#include "eventloop/AbstractExecutor.h"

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
    using moodycamel::ConsumerToken;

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
        using RepeatedCallback = AnyInvocable<ExecutableType(uint32_t)>;


        DefaultExecutor() = delete;

        explicit DefaultExecutor(EventLoopType *loop, const ExecutorID &id);
        ~DefaultExecutor() override;

        void start() override;
        void shutdown() override;

        [[nodiscard]] bool isRunning() const override;
        [[nodiscard]] bool isTerminated() const override;
        [[nodiscard]] bool inLoopThread() const override;

        void execute(ExecutableType &&elem) override;

        void expiresAfter(int64_t tick, int64_t id) override;
        void expiresAt(int64_t tick, int64_t id) override;

        uint32_t getCurrentTick() const override;

    protected:
        void onTimeout(TimeoutCallback &&func) override;

        void onRepeatedTick(RepeatedCallback &&func);
        void setRepeatedTick(int64_t tick);

        void beginProcess() override;
        bool process(int weight) override;
        void afterProcess() override;


        void dispose() override;

        static DefaultExecutor *currentInThreadExecutor();

    private:
        static constexpr size_t kMaxBatchSize = 64;

        // 只在一级队列锁内读写，出队时与执行位一起完成所有权交接。
        bool queued_ = false;

        // 生命周期与任务发布共享原子状态，初始化位和终止位一旦设置便不再清除。
        atomic<unsigned> state_;

        ConcurrentQueue<ExecutableType> queue_;
        ConsumerToken token_;

        // 启动前必须设置，启动后不再修改；工厂可能在调用线程或计时线程执行。
        TimeoutCallback timeout_;

#pragma region Repeated tick defintions
        int64_t repeatedTick_;
        RepeatedCallback repeatedCallback_;
#pragma endregion
    };
}
