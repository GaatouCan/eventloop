#include "eventloop/SignalWatcher.h"

#include <atomic>
#include <spdlog/spdlog.h>

#if defined(_WIN32) || defined(_WIN64)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <signal.h>
#endif

namespace uranus::eventloop {
    namespace detail {
        void StorePendingSignal(const PendingSignal pending) noexcept {
            SignalWatcher::Instance()->signal_.store(pending, std::memory_order_relaxed);
        }
    }

    namespace {
        static_assert(std::atomic<PendingSignal>::is_always_lock_free, "Signal handlers require a lock-free atomic pending signal.");

#if defined(_WIN32) || defined(_WIN64)
        BOOL WINAPI ConsoleCtrlHandler(const DWORD ctrl_type) {
            switch (ctrl_type) {
                case CTRL_C_EVENT:
                case CTRL_BREAK_EVENT:
                    detail::StorePendingSignal(PendingSignal::kInterrupt);
                    return TRUE;
                case CTRL_CLOSE_EVENT:
                case CTRL_LOGOFF_EVENT:
                case CTRL_SHUTDOWN_EVENT:
                    detail::StorePendingSignal(PendingSignal::kTerminate);
                    return TRUE;
                default: return FALSE;
            }
        }
#else
        extern "C" void PosixSignalHandler(const int signo) {
            switch (signo) {
                case SIGINT:
                    detail::StorePendingSignal(PendingSignal::kInterrupt);
                    return;
                case SIGTERM:
                    detail::StorePendingSignal(PendingSignal::kTerminate);
                    return;
                case SIGHUP:
                    detail::StorePendingSignal(PendingSignal::kHangup);
                    return;
                default: return;
            }
        }
#endif
    }

    SignalWatcher::SignalWatcher()
        : signal_(PendingSignal::kNone) {
    }

    SignalWatcher::~SignalWatcher() = default;

    SignalWatcher *SignalWatcher::Instance() {
        static auto *instance = new SignalWatcher();
        return instance;
    }

    void SignalWatcher::InstallSignalHandler() {
        std::call_once(install_once_, [] {
#if defined(_WIN32) || defined(_WIN64)
            if (SetConsoleCtrlHandler(&ConsoleCtrlHandler, TRUE) == FALSE) {
                SPDLOG_WARN("Install console control handler failed, error[{}]", GetLastError());
                return;
            }
            SPDLOG_INFO("Installed process console control handler");
#elif defined(__APPLE__) || defined(__linux__)
            struct sigaction action{};
            action.sa_handler = &PosixSignalHandler;
            sigemptyset(&action.sa_mask);
            action.sa_flags = SA_RESTART;

            constexpr int signals[] = {SIGINT, SIGTERM, SIGHUP};
            for (const int signo: signals) {
                if (::sigaction(signo, &action, nullptr) != 0) {
                    SPDLOG_WARN("Install signal handler for [{}] failed, error[{}]", signo, errno);
                }
            }
            SPDLOG_INFO("Installed process signal handlers");
#else
            SPDLOG_WARN("Signal handling is not supported on this platform");
#endif
        });
    }

    PendingSignal SignalWatcher::GetCurrentSignal() const {
        return signal_.load(std::memory_order_acquire);
    }
}
