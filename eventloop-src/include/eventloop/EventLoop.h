#pragma once

#include "eventloop/ExecutorID.h"

#include <memory>
#include <set>
#include <absl/functional/any_invocable.h>
#include <common/noncopy.h>


namespace uranus::eventloop {

    using std::shared_ptr;
    using std::set;
    using absl::AnyInvocable;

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

        [[nodiscard]] virtual int32_t id() const = 0;

        virtual void run(int num) = 0;
        [[nodiscard]] virtual bool isRunning() const = 0;
        [[nodiscard]] virtual bool isTerminated() const = 0;

        // 只请求停机并安排清理，不等待所有工作线程退出。
        virtual void shutdownGracefully() = 0;

        [[nodiscard]] virtual shared_ptr<ExecutorType> find(const ExecutorID &id) const = 0;

        virtual void onSignal(const set<int> &signals, AnyInvocable<void()> &&cb) = 0;

    protected:
        [[nodiscard]] virtual uint32_t getCurrentTick() const = 0;

        virtual void expiresAfter(const ExecutorID &eid, int64_t tick, int64_t tid) = 0;
        virtual void expiresAt(const ExecutorID &eid, int64_t tick, int64_t tid) = 0;
    };
}
