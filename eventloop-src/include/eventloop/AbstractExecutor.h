#pragma once

#include "Executor.h"

#include <atomic>
#include <memory>


namespace uranus::eventloop {

    using std::atomic;
    using std::shared_ptr;
    using std::make_shared;
    using std::enable_shared_from_this;


    template<class Ex>
    class AbstractExecutor : public virtual Executor<Ex>, public enable_shared_from_this<AbstractExecutor<Ex> > {

        template<ExecutorType E>
        friend class AbstractEventLoop;

    public:
        using ExecutableType = kClearType<Ex>;
        using EventLoopType = EventLoop<ExecutableType>;

        AbstractExecutor() = delete;

        AbstractExecutor(EventLoopType *loop, const ExecutorID &id);
        ~AbstractExecutor() override;

        [[nodiscard]] EventLoopType *eventloop() const override {
            return loop_;
        }

        [[nodiscard]] ExecutorID id() const override {
            return id_;
        }

    protected:
        // 执行与清理回调由调度器串行调用，约定不得抛异常。
        virtual void handleExecutable(ExecutableType &&elem) = 0;
        virtual void disposeExecutable(ExecutableType &&elem) = 0;

    private:
        // 不持有事件循环所有权，使用此指针的调用必须保证事件循环仍然存活。
        EventLoopType *const loop_;
        const ExecutorID id_;
    };

    template<class Ex>
    AbstractExecutor<Ex>::AbstractExecutor(EventLoopType *loop, const ExecutorID &id)
        : loop_(loop),
          id_(id) {
    }

    template<class Ex>
    AbstractExecutor<Ex>::~AbstractExecutor() = default;
}
