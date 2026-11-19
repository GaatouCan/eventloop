#pragma once

#include "eventloop/Executor.h"

#include <atomic>
#include <memory>


namespace uranus::eventloop {

    using std::atomic;
    using std::shared_ptr;
    using std::make_shared;
    using std::enable_shared_from_this;


    template<class Ex>
    class AbstractExecutor : public virtual Executor<Ex>, public enable_shared_from_this<AbstractExecutor<Ex> > {

        template<ExecutorType>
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
        virtual void handleExecutable(ExecutableType &&elem) noexcept = 0;
        virtual void disposeExecutable(ExecutableType &&elem) noexcept = 0;

    private:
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
