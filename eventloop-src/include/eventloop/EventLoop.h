#pragma once

#include "BaseEventLoop.h"
#include "ExecutorID.h"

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

        virtual void Execute(const ExecutorID &, ExecutableType &&) = 0;

        [[nodiscard]] virtual shared_ptr<ExecutorType> FindExecutor(const ExecutorID &id) const = 0;
        [[nodiscard]] virtual vector<shared_ptr<ExecutorType>> GetAllExecutors() const = 0;

    protected:
        [[nodiscard]] virtual uint32_t GetCurrentTick() const = 0;
        virtual void Timeout(const ExecutorID &eid, int64_t tick, int32_t tid) = 0;
        /** 在绝对 tick at 触发一次定时；at 约定为未回绕的绝对 tick（入轮按 mod 2^32 折算），合法性由 Executor 判定。 */
        virtual void TimeoutAt(const ExecutorID &eid, int64_t at, int32_t tid) = 0;
    };
}
