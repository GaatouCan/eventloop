#pragma once

#include "BaseEventLoop.h"
#include "ExecutorID.h"

#include <memory>
#include <vector>

#ifdef EVENTLOOP_SPDLOG_ACTIVE
#include <spdlog/spdlog.h>
#endif


namespace uranus::eventloop {

    using std::shared_ptr;
    using std::vector;

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    template<class Ex>
    class Executor;

    template<class Ex>
    class EventLoop : public BaseEventLoop {

    public:
        using ExecutableType = kClearType<Ex>;
        using ExecutorType = Executor<ExecutableType>;

        EventLoop() = default;
        ~EventLoop() override = default;

        DISABLE_COPY_MOVE(EventLoop)

        void Run(int num) override = 0;
        void Start(int num) override = 0;

        void ShutdownGracefully() override = 0;

        [[nodiscard]] bool IsRunning() const override = 0;

        virtual void Execute(ExecutableType &&) = 0;

        [[nodiscard]] virtual shared_ptr<ExecutorType> FindExecutor(const ExecutorID &id) const = 0;
        [[nodiscard]] virtual vector<shared_ptr<ExecutorType>> GetAllExecutors() const = 0;

#ifdef EVENTLOOP_SPDLOG_ACTIVE
        [[nodiscard]] virtual shared_ptr<spdlog::logger> GetEventLoopLogger() const = 0;
#endif
    };
}
