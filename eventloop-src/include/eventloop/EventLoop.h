#pragma once

#include "eventloop.export.h"

#include <common/noncopy.h>

#include <memory>
#include <vector>
#include <functional>


namespace uranus::eventloop {

    using std::shared_ptr;
    using std::vector;
    using std::function;

    // class Executor;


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
    };
}
