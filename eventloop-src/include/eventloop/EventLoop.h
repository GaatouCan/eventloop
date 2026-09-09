#pragma once

#include "ExecutorID.h"

#include <common/noncopy.h>

#include <memory>
#include <vector>
#include <functional>


namespace uranus::eventloop {

    using std::shared_ptr;
    using std::vector;
    using std::function;

    template<class Ex>
    class Executor;


    /**
     * Abstract interface for an executor-owning event loop.
     *
     * The loop owns its registered executors. Callers should not retain the
     * shared_ptr returned by this interface for long-lived bindings. Store a
     * weak_ptr<Executor> instead, call lock() immediately before use, and skip
     * the operation when the executor has expired.
     */
    template<class Ex>
    class EventLoop {

    public:
        // using ExecutorType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<Ex>>>;
        using ExecutableType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<Ex>>>;

        EventLoop() = default;
        virtual ~EventLoop() = default;

        DISABLE_COPY_MOVE(EventLoop)

        /** Runs the event loop with the requested number of worker threads. */
        virtual void Run(int num) = 0;

        /** Requests loop-wide shutdown from an external coordinating thread. */
        virtual void Shutdown() = 0;

        /** Returns whether the loop still accepts and processes work. */
        [[nodiscard]] virtual bool IsRunning() const = 0;

        [[nodiscard]] virtual shared_ptr<Executor<ExecutableType>> FindExecutor(const ExecutorID &id) const = 0;

        /** Returns a snapshot whose strong references keep the listed executors alive. */
        [[nodiscard]] virtual vector<shared_ptr<Executor<ExecutableType>>> GetAllExecutors() const = 0;

        virtual void Execute(ExecutableType &&) = 0;
    };
}
