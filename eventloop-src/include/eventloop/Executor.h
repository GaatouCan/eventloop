#pragma once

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
        using TimeoutCallback = absl::AnyInvocable<ExecutableType(int64_t, uint32_t)>;

        Executor() = default;
        virtual ~Executor() = default;

        DISABLE_COPY_MOVE(Executor)

        [[nodiscard]] virtual EventLoopType *GetEventLoop() const = 0;

        virtual void Start() = 0;
        virtual void Shutdown() = 0;

        [[nodiscard]] virtual bool IsRunning() const = 0;
        [[nodiscard]] virtual bool IsTerminated() const = 0;
        [[nodiscard]] virtual bool RunInThread() const = 0;

        virtual void Execute(ExecutableType &&) = 0;

        virtual void ExpiresAfter(int64_t tick, int64_t id) = 0;
        virtual void ExpiresAt(int64_t tick, int64_t id) = 0;

        virtual uint32_t GetCurrentTick() const = 0;

    protected:
        virtual void OnTimeout(TimeoutCallback &&func) = 0;

        virtual bool Process(int weight) = 0;
        virtual void Dispose() = 0;
    };

    template<class T>
    concept ExecutorType = requires
    {
        typename T::ExecutableType;
    };
}
