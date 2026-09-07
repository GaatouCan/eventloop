#pragma once

#include "eventloop.export.h"
#include "ExecutorID.h"

#include <common/noncopy.h>


namespace uranus::eventloop {

    class EventLoop;

    /**
     * Abstract handle for submitting work owned by an EventLoop.
     *
     * Application components should retain weak_ptr<Executor>, not shared_ptr,
     * for long-lived bindings. Before each operation, promote the weak pointer
     * with lock() and verify that the executor is still alive and running.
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

        virtual void Start() = 0;

        /** Stops this executor and prevents queued work from starting. */
        virtual void Shutdown() = 0;

        /** Returns whether both this executor and its event loop accept work. */
        [[nodiscard]] virtual bool IsRunning() const = 0;

    protected:
        /** Processes one weighted batch from the executor's task queue. */
        virtual bool Process(int weight) = 0;

        virtual void Dispose() = 0;
    };

    template<class T>
    concept ExecutorType = std::derived_from<T, Executor>;
}
