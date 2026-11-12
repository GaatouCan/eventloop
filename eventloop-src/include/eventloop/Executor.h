#pragma once

#include "ExecutorID.h"

#include <common/noncopy.h>

#include <cstdint>
#include <absl/functional/any_invocable.h>


namespace uranus::eventloop {

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    template<class Ex>
    class EventLoop;

    template<class Ex>
    class Executor {

    public:
        using ExecutableType = kClearType<Ex>;
        using EventLoopType = EventLoop<ExecutableType>;
        // 定时任务工厂在计时线程或立即到期的调用线程执行，生成的任务再交给执行器。
        using TimeoutCallback = absl::AnyInvocable<ExecutableType(int64_t, uint32_t)>;

        Executor() = default;
        virtual ~Executor() = default;

        DISABLE_COPY_MOVE(Executor)

        [[nodiscard]] virtual EventLoopType *eventloop() const = 0;
        [[nodiscard]] virtual ExecutorID id() const = 0;

        virtual void start() = 0;
        virtual void shutdown() = 0;

        [[nodiscard]] virtual bool isRunning() const = 0;
        [[nodiscard]] virtual bool isTerminated() const = 0;
        [[nodiscard]] virtual bool runInThread() const = 0;

        virtual void execute(ExecutableType &&) = 0;

        virtual void expiresAfter(int64_t tick, int64_t id) = 0;
        virtual void expiresAt(int64_t tick, int64_t id) = 0;

        virtual uint32_t getCurrentTick() const = 0;

    protected:
        virtual void onTimeout(TimeoutCallback &&func) = 0;

        virtual bool process(int weight) = 0;
        virtual void dispose() = 0;
    };

    template<class T>
    concept ExecutorType = requires
    {
        typename T::ExecutableType;
    };
}
