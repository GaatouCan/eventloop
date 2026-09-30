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

        [[nodiscard]] ExecutorID GetExecutorID() const override { return id_; }
        [[nodiscard]] EventLoopType *GetEventLoop() const override { return loop_; }

    protected:
        virtual void ProcessExecutable(ExecutableType &&elem) = 0;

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
