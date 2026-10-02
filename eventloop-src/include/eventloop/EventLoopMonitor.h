#pragma once

#include "eventloop.export.h"

#include <thread>
#include <absl/container/flat_hash_set.h>
#include <common/Singleton.h>

#if defined(__linux__) || defined(__APPLE__)
#include <signal.h>
#endif

namespace uranus::eventloop {

    class BaseEventLoop;

    using absl::flat_hash_set;

    /**
     * Linux/macOS: call Instance() on the main thread BEFORE creating any other
     * threads (including event-loop workers). SIGINT/SIGTERM are blocked there and inherited
     * by new threads, then consumed by a dedicated sigwait thread.
     * Do not ignore/unblock these signals or install another consumer while active.
     * SIGINT/SIGTERM are the normal shutdown path; the listener exits after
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
         * Registration/startup must finish before signal-triggered shutdown is requested.
         */
        void Register(BaseEventLoop *loop);

    private:
        void ShutdownLoops();

    private:
        flat_hash_set<BaseEventLoop *> loops_;
#if defined(__linux__) || defined(__APPLE__)
        sigset_t signals_{};
#endif
        // Join the listener before destroying the registry and signal set.
        std::jthread thread_;
    };

}
