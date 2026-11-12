#pragma once

#include "BaseEventLoop.h"
#include "ExecutorID.h"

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

        void run(int num) override = 0;
        void start(int num) override = 0;

        void shutdownGracefully() override = 0;

        [[nodiscard]] bool isRunning() const override = 0;

        // [[nodiscard]] virtual vector<shared_ptr<ExecutorType>> getAllExecutors() const = 0;

    protected:
        [[nodiscard]] virtual uint32_t getCurrentTick() const = 0;

        virtual void expiresAfter(const shared_ptr<ExecutorType> &exec, int64_t tick, int64_t tid) = 0;
        virtual void expiresAt(const shared_ptr<ExecutorType> &exec, int64_t tick, int64_t tid) = 0;
    };
}
