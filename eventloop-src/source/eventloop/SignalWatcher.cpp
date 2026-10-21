#include "eventloop/SignalWatcher.h"

#include <atomic>
#include <vector>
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
    namespace {
        static_assert(std::atomic<PendingSignal>::is_always_lock_free, "Signal handlers require a lock-free atomic pending signal.");
        static_assert(std::atomic<uint32_t>::is_always_lock_free, "Signal handlers require a lock-free listening mask.");

#if defined(_WIN32) || defined(_WIN64)
        static_assert(static_cast<int>(PendingSignal::kCtrlShutdown) < 32, "Listening mask is a 32-bit bitmap.");
#else
        static_assert(static_cast<int>(PendingSignal::kSigXfsz) < 32, "Listening mask is a 32-bit bitmap.");
#endif

        constexpr uint32_t SignalBit(const PendingSignal pending) noexcept {
            return 1u << static_cast<int>(pending);
        }

        // 平台原生码 → PendingSignal 的唯一映射表；无法识别的码返回 kNone。
        PendingSignal MapSignal(const int code) noexcept {
#if defined(_WIN32) || defined(_WIN64)
            switch (code) {
                case CTRL_C_EVENT: return PendingSignal::kCtrlC;
                case CTRL_BREAK_EVENT: return PendingSignal::kCtrlBreak;
                case CTRL_CLOSE_EVENT: return PendingSignal::kCtrlClose;
                case CTRL_LOGOFF_EVENT: return PendingSignal::kCtrlLogoff;
                case CTRL_SHUTDOWN_EVENT: return PendingSignal::kCtrlShutdown;
                default: return PendingSignal::kNone;
            }
#else
            switch (code) {
                case SIGHUP: return PendingSignal::kSigHup;
                case SIGINT: return PendingSignal::kSigInt;
                case SIGQUIT: return PendingSignal::kSigQuit;
                case SIGUSR1: return PendingSignal::kSigUsr1;
                case SIGUSR2: return PendingSignal::kSigUsr2;
                case SIGPIPE: return PendingSignal::kSigPipe;
                case SIGALRM: return PendingSignal::kSigAlrm;
                case SIGTERM: return PendingSignal::kSigTerm;
                case SIGCHLD: return PendingSignal::kSigChld;
                case SIGXCPU: return PendingSignal::kSigXcpu;
                case SIGXFSZ: return PendingSignal::kSigXfsz;
                default: return PendingSignal::kNone;
            }
#endif
        }

#if defined(_WIN32) || defined(_WIN64)
        BOOL WINAPI ConsoleCtrlHandler(const DWORD ctrl_type) {
            // 未监听的事件返回 FALSE，交还默认处理链。
            return detail::StorePendingSignal(MapSignal(static_cast<int>(ctrl_type))) ? TRUE : FALSE;
        }
#else
        extern "C" void PosixSignalHandler(const int signo) {
            detail::StorePendingSignal(MapSignal(signo));
        }
#endif
    }

    namespace detail {
        bool StorePendingSignal(const PendingSignal pending) noexcept {
            if (pending == PendingSignal::kNone) {
                return false;
            }

            auto *watcher = SignalWatcher::Instance();
            if ((watcher->listening_.load(std::memory_order_acquire) & SignalBit(pending)) == 0) {
                return false;
            }

            watcher->signal_.store(pending, std::memory_order_relaxed);
            return true;
        }
    }

    SignalWatcher::SignalWatcher()
        : signal_(PendingSignal::kNone),
          listening_(0) {
    }

    SignalWatcher::~SignalWatcher() = default;

    SignalWatcher *SignalWatcher::Instance() {
        static auto *instance = new SignalWatcher();
        return instance;
    }

    void SignalWatcher::ListenSignal(
        const std::set<int> &signals,
        BaseEventLoop *loop,
        absl::AnyInvocable<void()> &handler
    ) {
        // TODO: loop/handler 的回调分发后续实现；签名中的 absl::AnyInvocable 届时改为 && sink 并 std::move 存入成员。

        std::call_once(install_once_, [&] {
            // 阶段一：原生码转枚举，单趟收集监听位图与安装清单。
            uint32_t mask = 0;
            std::vector<int> accepted;
            accepted.reserve(signals.size());

            for (const int code: signals) {
                const auto pending = MapSignal(code);
                if (pending == PendingSignal::kNone) {
                    SPDLOG_WARN("ListenSignal skips unsupported signal code[{}]", code);
                    continue;
                }

                mask |= SignalBit(pending);
                accepted.push_back(code);
            }

            // 位图先于任何安装可见，避免安装窗口期到达的信号被误判未监听而丢掉。
            listening_.store(mask, std::memory_order_release);

            // 阶段二：仅安装集合内的信号，其余保持系统默认处置。
#if defined(_WIN32) || defined(_WIN64)
            if (mask != 0) {
                if (SetConsoleCtrlHandler(&ConsoleCtrlHandler, TRUE) == FALSE) {
                    SPDLOG_WARN("Install console control handler failed, error[{}]", GetLastError());
                } else {
                    SPDLOG_INFO("Installed process console control handler");
                }
            }
#elif defined(__APPLE__) || defined(__linux__)
            struct sigaction action{};
            action.sa_handler = &PosixSignalHandler;
            sigemptyset(&action.sa_mask);
            action.sa_flags = SA_RESTART;

            for (const int code: accepted) {
                if (::sigaction(code, &action, nullptr) != 0) {
                    SPDLOG_WARN("Install signal handler for [{}] failed, error[{}]", code, errno);
                }
            }
            SPDLOG_INFO("Installed process signal handlers");
#else
            SPDLOG_WARN("Signal handling is not supported on this platform");
#endif

            SPDLOG_INFO("SignalWatcher listening mask[{}] ({} signals)", mask, accepted.size());
        });
    }

    PendingSignal SignalWatcher::GetCurrentSignal() const {
        return signal_.load(std::memory_order_acquire);
    }
}
