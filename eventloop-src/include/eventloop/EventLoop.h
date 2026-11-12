#pragma once

#include "ExecutorID.h"

#include <common/noncopy.h>

#include <cstdint>
#include <memory>
#include <vector>


namespace uranus::eventloop {

    using std::shared_ptr;
    using std::vector;

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    template<class Ex>
    class Executor;

    template<class Ex>
    class EventLoop  {

    public:
        using ExecutableType = kClearType<Ex>;
        using ExecutorType = Executor<ExecutableType>;

        EventLoop() = default;
        virtual ~EventLoop() = default;

        DISABLE_COPY_MOVE(EventLoop)

        virtual void run(int num) = 0;
        virtual void start(int num) = 0;

        // 只请求停机并安排清理，不等待所有工作线程退出。
        virtual void shutdownGracefully() = 0;

        [[nodiscard]] virtual bool isRunning() const = 0;

        // [[nodiscard]] virtual vector<shared_ptr<ExecutorType>> getAllExecutors() const = 0;

    protected:
        [[nodiscard]] virtual uint32_t getCurrentTick() const = 0;

        virtual void expiresAfter(const shared_ptr<ExecutorType> &exec, int64_t tick, int64_t tid) = 0;
        virtual void expiresAt(const shared_ptr<ExecutorType> &exec, int64_t tick, int64_t tid) = 0;
    };
}
