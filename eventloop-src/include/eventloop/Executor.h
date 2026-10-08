#pragma once

#include <cstdint>
#include <type_traits>
#include <common/noncopy.h>


namespace uranus::eventloop {

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    template<class Ex>
    class EventLoop;

    using ExecutorID = int32_t;
    inline constexpr auto kInvalidExecutorID = -1;

    template<class Ex>
    class Executor {

    public:
        using ExecutableType = kClearType<Ex>;
        using EventLoopType = EventLoop<ExecutableType>;

        Executor() = default;
        virtual ~Executor() = default;

        DISABLE_COPY_MOVE(Executor)

        [[nodiscard]] virtual EventLoopType *GetEventLoop() const = 0;
        [[nodiscard]] virtual ExecutorID GetExecutorID() const = 0;

        virtual void Start() = 0;
        virtual void Shutdown() = 0;

        [[nodiscard]] virtual bool IsRunning() const = 0;

        virtual void Execute(ExecutableType &&) = 0;

    protected:
        virtual bool Process(int weight) = 0;
        virtual void Dispose() = 0;
    };

    template<class T>
    concept ExecutorType = requires
    {
        typename T::ExecutableType;
    };
}
