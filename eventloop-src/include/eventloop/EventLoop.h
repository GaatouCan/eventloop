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


    /**
     * Abstract interface for an executor-owning event loop.
     *
     * The loop owns its registered executors. Callers should not retain the
     * shared_ptr returned by this interface for long-lived bindings. Store a
     * weak_ptr<Executor> instead, call lock() immediately before use, and skip
     * the operation when the executor has expired.
     */
    class EVENTLOOP_API EventLoop {

    public:
        EventLoop();
        virtual ~EventLoop();

        DISABLE_COPY_MOVE(EventLoop)

        /** Runs the event loop with the requested number of worker threads. */
        virtual void Run(int num) = 0;

        /** Requests loop-wide shutdown from an external coordinating thread. */
        virtual void Shutdown() = 0;

        /** Returns whether the loop still accepts and processes work. */
        [[nodiscard]] virtual bool IsRunning() const = 0;

        /**
         * Creates a registered executor.
         *
         * Use the returned shared_ptr only for immediate setup or handoff.
         * Long-lived consumers should retain a weak_ptr and lock it on demand.
         */
        virtual shared_ptr<Executor> BuildExecutor() = 0;

        /** Finds an executor and returns a temporary strong reference to it. */
        [[nodiscard]] virtual shared_ptr<Executor> FindExecutor(const ExecutorID &id) const = 0;

        /** Returns a strong-reference snapshot intended for short-lived inspection. */
        [[nodiscard]] virtual vector<shared_ptr<Executor>> GetAllExecutors() const = 0;

    protected:
        /** Finalizes loop-owned resources after all workers have stopped. */
        virtual void CleanUp() = 0;
    };
}
