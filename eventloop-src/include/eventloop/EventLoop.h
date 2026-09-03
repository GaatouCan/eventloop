#pragma once

#include "eventloop/eventloop.export.h"
#include "eventloop/ExecutorID.h"

#include <memory>
#include <vector>
#include <functional>


namespace uranus::actor {

    using std::shared_ptr;
    using std::vector;
    using std::function;

    class Executor;

    class EVENTLOOP_API EventLoop {

    public:
        EventLoop();
        virtual ~EventLoop();

        EventLoop(const EventLoop&) = delete;
        EventLoop &operator=(const EventLoop&) = delete;

        EventLoop(EventLoop &&) noexcept = delete;
        EventLoop &operator=(EventLoop &&) noexcept = delete;

        virtual void Run(int num) = 0;
        virtual void Shutdown() = 0;

        // virtual shared_ptr<Executor> BuildExecutor() = 0;
        //
        // [[nodiscard]] virtual shared_ptr<Executor> FindExecutor(const ExecutorID &id) const = 0;
        // [[nodiscard]] virtual vector<shared_ptr<Executor>> GetAllExecutors() const = 0;

    protected:
        virtual void CleanUp() = 0;
    };
}
