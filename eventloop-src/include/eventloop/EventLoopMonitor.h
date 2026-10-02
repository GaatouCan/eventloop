#pragma once

#include "eventloop.export.h"

#include <thread>
#include <csignal>
#include <absl/container/flat_hash_set.h>
#include <common/Singleton.h>

namespace uranus::eventloop {

    class BaseEventLoop;

    using absl::flat_hash_set;

    /**
     * Linux/macOS: call Instance() on the main thread BEFORE creating any other
     * threads (including event-loop workers). SIGINT is blocked there and inherited
     * by new threads, then consumed by a dedicated sigwait thread.
     * Do not ignore/unblock SIGINT or install another SIGINT consumer while active.
     * SIGINT is the normal shutdown path; the detached listener exits after
     * requesting loop shutdown, and the process owns final resource cleanup.
     */
    class EVENTLOOP_API EventLoopMonitor : public Singleton<EventLoopMonitor> {

        friend class Singleton;

        EventLoopMonitor();

    public:
        /**
         * Non-owning registration; nullptr and duplicates are ignored.
         * Register all loops on the main thread before starting the server.
         * The registry is fixed afterwards; loops stay alive until process exit.
         * Registration/startup must finish before SIGINT shutdown is requested.
         */
        void Register(BaseEventLoop *loop);

    private:
        void ShutdownLoops();

    private:
        std::jthread thread_;
        sigset_t signals_;
        flat_hash_set<BaseEventLoop *> loops_;
    };

}
