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
        explicit AbstractExecutor(EventLoopType *loop);

        ~AbstractExecutor() override;

        [[nodiscard]] EventLoopType *eventloop() const override {
            return loop_;
        }

    protected:
        virtual void handleExecutable(ExecutableType &&elem) = 0;
        virtual void disposeExecutable(ExecutableType &&elem) = 0;

    private:
        EventLoopType *const loop_;
    };

    template<class Ex>
    AbstractExecutor<Ex>::AbstractExecutor(EventLoopType *loop)
        : loop_(loop) {
    }

    template<class Ex>
    AbstractExecutor<Ex>::~AbstractExecutor() = default;
}
