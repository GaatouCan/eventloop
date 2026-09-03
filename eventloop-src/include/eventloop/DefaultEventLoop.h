#pragma once

#include "eventloop/AbstractEventLoop.h"
#include "eventloop/DefaultExecutor.h"

#include <deque>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <vector>
#include <memory>
#include <atomic>

#include <absl/container/flat_hash_set.h>


namespace uranus::actor {

    namespace detail {
        enum class DefaultEventLoopState {
            kInitial,
            kRunning,
            kShuttingDown,
            kTerminated,
        };
    }

    using std::thread;
    using std::mutex;
    using std::condition_variable;
    using std::deque;
    using std::vector;
    using std::unique_lock;
    using std::unique_ptr;
    using std::shared_ptr;
    using std::weak_ptr;
    using std::atomic;
    using std::make_shared;
    using absl::flat_hash_set;


    class EVENTLOOP_API DefaultEventLoop final : public AbstractEventLoop {

        friend class DefaultExecutor;

        struct QueueNode final {
            ExecutorID id;
            weak_ptr<DefaultExecutor> exec;
        };

    public:
        DefaultEventLoop();
        ~DefaultEventLoop() override;

        void Run(int num) override;
        void Shutdown() override;

    protected:
        void CleanUp() override;

    private:
        bool PushExecutor(const weak_ptr<DefaultExecutor> &exec);

        void WorkerLoop();

    protected:
        shared_ptr<AbstractExecutor> CreateExecutor(const ExecutorID &id) override;

    private:
        atomic<detail::DefaultEventLoopState> state_;

        mutex mtx_;
        condition_variable cv_;

        deque<QueueNode> pending_;
        flat_hash_set<ExecutorID> queued_;

        vector<thread> workers_;
    };
}

