#pragma once

#include "BaseEventLoop.h"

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

        [[nodiscard]] virtual vector<shared_ptr<ExecutorType>> GetAllExecutors() const = 0;

    protected:
        [[nodiscard]] virtual uint32_t GetCurrentTick() const = 0;

        virtual void ExpiresAfter(const shared_ptr<ExecutorType> &exec, int64_t tick, int64_t tid) = 0;
        virtual void ExpiresAt(const shared_ptr<ExecutorType> &exec, int64_t tick, int64_t tid) = 0;
    };
}
