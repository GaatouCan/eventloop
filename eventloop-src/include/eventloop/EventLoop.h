#pragma once

#include <memory>
#include <vector>


namespace uranus::eventloop {

    using std::shared_ptr;
    using std::vector;
    using ExecutorID = int32_t;

    template<class Ex>
    class Executor;

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    template<class Ex>
    class EventLoop {

    public:
        using ExecutableType = kClearType<Ex>;
        using ExecutorType = Executor<ExecutableType>;

        EventLoop() = default;
        virtual ~EventLoop() = default;

        DISABLE_COPY_MOVE(EventLoop)

        [[nodiscard]] virtual const char *GetEventLoopName() const noexcept = 0;

        virtual void Run(int num) = 0;
        virtual void Start(int num) = 0;

        virtual void ShutdownGracefully() = 0;

        [[nodiscard]] virtual bool IsRunning() const = 0;

        virtual void Execute(ExecutableType &&) = 0;

        [[nodiscard]] virtual shared_ptr<ExecutorType> FindExecutor(const ExecutorID &id) const = 0;
        [[nodiscard]] virtual vector<shared_ptr<ExecutorType>> GetAllExecutors() const = 0;
    };
}
