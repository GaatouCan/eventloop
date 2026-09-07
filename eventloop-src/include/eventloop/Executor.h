#pragma once

#include "eventloop.export.h"
#include "ExecutorID.h"

#include <common/noncopy.h>


namespace uranus::eventloop {

    class EventLoop;

    /**
     * Abstract handle for submitting work owned by an EventLoop.
     *
     * The creator retains shared ownership until configuration and Start complete.
     * Application components then retain weak_ptr<Executor> for long-lived bindings
     * and promote it with lock() for each operation. Work may be buffered before Start.
     */
    class EVENTLOOP_API Executor {

    public:
        Executor();
        virtual ~Executor();

        DISABLE_COPY_MOVE(Executor)

        /** Returns the stable identifier assigned by the owning event loop. */
        [[nodiscard]] virtual ExecutorID GetExecutorID() const = 0;

        /** Returns the non-owning pointer to the event loop that owns this executor. */
        [[nodiscard]] virtual EventLoop *GetEventLoop() const = 0;

        /** Registers a configured executor unless it has already been shut down. */
        virtual void Start() = 0;

        /** Stops this executor and prevents queued work from starting. */
        virtual void Shutdown() = 0;

        /** Returns whether this executor has started and both it and its event loop are running. */
        [[nodiscard]] virtual bool IsRunning() const = 0;

    protected:
        /** Processes one weighted batch from the executor's task queue. */
        virtual bool Process(int weight) = 0;

        virtual void Dispose() = 0;
    };

    template<class T>
    concept ExecutorType = std::derived_from<T, Executor>;
}
