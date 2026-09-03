#pragma once

#include "eventloop/AbstractExecutor.h"
#include "eventloop/internal/ConcurrentQueue.h"

#include <functional>


namespace uranus::actor {

    namespace detail {
        enum class DefaultExecutorState {
            kIdle,
            kPending,
            kRunning,
            kTerminated,
        };
    }

    class DefaultEventLoop;

    using std::move_only_function;
    using moodycamel::ConcurrentQueue;
    using Runnable = move_only_function<void()>;


    class EVENTLOOP_API DefaultExecutor : public AbstractExecutor {

        friend class DefaultEventLoop;

    public:
        DefaultExecutor() = delete;

        DefaultExecutor(DefaultEventLoop *loop, const ExecutorID &id);
        ~DefaultExecutor() override;

        void Execute(Runnable &&task);
        void Dispose(Runnable &&func);

        void Shutdown() override;

    protected:
        bool Process(int weight) override;

    private:
        atomic<detail::DefaultExecutorState> state_;
        ConcurrentQueue<Runnable> queue_;

        Runnable close_cb_;
    };
}
