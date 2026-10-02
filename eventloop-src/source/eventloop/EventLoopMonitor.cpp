#include "eventloop/EventLoopMonitor.h"
#include "eventloop/BaseEventLoop.h"

#include <cstdio>
#include <exception>

#if defined(__linux__) || defined(__APPLE__)
#include <cerrno>
#include <stdexcept>
#include <system_error>
#include <pthread.h>
#endif


namespace uranus::eventloop {
    EventLoopMonitor::EventLoopMonitor()
#if defined(__linux__) || defined(__APPLE__)
        : signals_()
#endif
    {
#if defined(__linux__) || defined(__APPLE__)
        sigemptyset(&signals_);
        constexpr int shutdown_signals[]{SIGINT, SIGTERM};
        for (const int signal: shutdown_signals) {
            // macOS drops ignored signals instead of delivering them to sigwait.
            struct sigaction action{};
            if (sigaction(signal, nullptr, &action) != 0) {
                throw std::system_error(errno, std::generic_category(), "sigaction");
            }
            if (action.sa_handler == SIG_IGN) {
                throw std::runtime_error("EventLoopMonitor requires SIGINT/SIGTERM not to be ignored");
            }
            sigaddset(&signals_, signal);
        }

        if (const int error = pthread_sigmask(SIG_BLOCK, &signals_, nullptr); error != 0) {
            throw std::system_error(error, std::generic_category(), "pthread_sigmask(SIGINT/SIGTERM)");
        }

        thread_ = std::jthread([this] {
            int signal = 0;
            int error;
            do {
                error = sigwait(&signals_, &signal);
            } while (error == EINTR);

            if (error != 0) {
                std::fprintf(stderr, "EventLoopMonitor: sigwait failed (%d)\n", error);
                std::terminate();
            }

            ShutdownLoops();
        });
#endif
    }

    void EventLoopMonitor::Register(BaseEventLoop *loop) {
        if (loop == nullptr)
            return;
        loops_.insert(loop);
    }

    void EventLoopMonitor::ShutdownLoops() {
        for (auto *loop: loops_) {
            try {
                // DefaultEventLoop asserts on shutdown before startup.
                if (loop->IsRunning())
                    loop->ShutdownGracefully();
            } catch (const std::exception &error) {
                std::fprintf(stderr, "EventLoopMonitor: shutdown failed: %s\n", error.what());
            } catch (...) {
                std::fprintf(stderr, "EventLoopMonitor: shutdown failed with an unknown exception\n");
            }
        }
    }
}
