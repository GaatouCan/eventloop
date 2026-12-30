#pragma once

#include "eventloop/ExecutorID.h"

#include <absl/functional/any_invocable.h>
#include <common/noncopy.h>


namespace uranus::eventloop {

    using absl::AnyInvocable;

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    template<class Ex>
    class EventLoop;

    template<class Ex>
    class Executor {

    public:
        using ExecutableType = kClearType<Ex>;
        using EventLoopType = EventLoop<ExecutableType>;
        using TimeoutCallback = AnyInvocable<ExecutableType(int64_t, uint32_t)>;

        Executor() = default;
        virtual ~Executor() = default;

        DISABLE_COPY_MOVE(Executor)

        [[nodiscard]] virtual EventLoopType *eventloop() const = 0;
        [[nodiscard]] virtual ExecutorID id() const = 0;

        virtual void start() = 0;
        virtual void shutdown() = 0;

        [[nodiscard]] virtual bool isRunning() const = 0;
        [[nodiscard]] virtual bool isTerminated() const = 0;
        [[nodiscard]] virtual bool inLoopThread() const = 0;

        virtual void execute(ExecutableType &&) = 0;

        virtual void expiresAfter(int64_t tick, int64_t id) = 0;
        virtual void expiresAt(int64_t tick, int64_t id) = 0;

        [[nodiscard]] virtual uint32_t getCurrentTick() const = 0;

    protected:
        virtual void onTimeout(TimeoutCallback &&cb) = 0;

        virtual void beginProcess() = 0;
        virtual bool process(int weight) = 0;
        virtual void afterProcess() = 0;

        virtual void dispose() = 0;
    };

    template<class T>
    concept ExecutorType = requires
    {
        typename T::ExecutableType;
    };
}
