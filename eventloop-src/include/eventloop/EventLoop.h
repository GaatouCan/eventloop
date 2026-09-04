#pragma once

#include "eventloop.export.h"
#include "ExecutorID.h"

#include <common/noncopy.h>

#include <memory>
#include <vector>
#include <functional>


namespace uranus::eventloop {

    using std::shared_ptr;
    using std::vector;
    using std::function;

    class Executor;


    class EVENTLOOP_API EventLoop {

    public:
        EventLoop();
        virtual ~EventLoop();

        DISABLE_COPY_MOVE(EventLoop)

        virtual void Run(int num) = 0;
        virtual void Shutdown() = 0;

        virtual shared_ptr<Executor> BuildExecutor() = 0;
        [[nodiscard]] virtual shared_ptr<Executor> FindExecutor(const ExecutorID &id) const = 0;
        [[nodiscard]] virtual vector<shared_ptr<Executor>> GetAllExecutors() const = 0;
        virtual void ForEachExecutor(const function<bool(const shared_ptr<Executor> &)> &func) const = 0;

    protected:
        virtual void CleanUp() = 0;
    };
}
