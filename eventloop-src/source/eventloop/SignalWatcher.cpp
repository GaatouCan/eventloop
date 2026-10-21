#include "eventloop/SignalWatcher.h"

#include <atomic>
#include <spdlog/spdlog.h>
#include <absl/container/flat_hash_map.h>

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

        // 平台原生码 → PendingSignal；无法识别的码返回 kNone。
        constexpr PendingSignal SignalMapping(const int code) noexcept {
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

#if defined(__APPLE__) || defined(__linux__)
        // PendingSignal → 信号编号，供 Install 反查。
        const absl::flat_hash_map<PendingSignal, int> kSignals = {
            {PendingSignal::kSigHup, SIGHUP},
            {PendingSignal::kSigInt, SIGINT},
            {PendingSignal::kSigQuit, SIGQUIT},
            {PendingSignal::kSigUsr1, SIGUSR1},
            {PendingSignal::kSigUsr2, SIGUSR2},
            {PendingSignal::kSigPipe, SIGPIPE},
            {PendingSignal::kSigAlrm, SIGALRM},
            {PendingSignal::kSigTerm, SIGTERM},
            {PendingSignal::kSigChld, SIGCHLD},
            {PendingSignal::kSigXcpu, SIGXCPU},
            {PendingSignal::kSigXfsz, SIGXFSZ},
        };
#endif

#if defined(_WIN32) || defined(_WIN64)
        BOOL WINAPI ConsoleCtrlHandler(const DWORD ctrl_type) {
            // 未监听的事件返回 FALSE，交还默认处理链。
            return detail::StorePendingSignal(SignalMapping(static_cast<int>(ctrl_type)));
        }
#else
        extern "C" void PosixSignalHandler(const int signo) {
            detail::StorePendingSignal(SignalMapping(signo));
        }
#endif
    }

    namespace detail {
        bool StorePendingSignal(const PendingSignal pending) noexcept {
            auto *watcher = SignalWatcher::Instance();
            if (!watcher->listening_.contains(pending)) {
                return false;
            }

            watcher->signal_.store(pending, std::memory_order_relaxed);
            return true;
        }
    }

    SignalWatcher::SignalWatcher()
        : signal_(PendingSignal::kNone) {
    }

    SignalWatcher::~SignalWatcher() = default;

    SignalWatcher *SignalWatcher::Instance() {
        static auto *instance = new SignalWatcher();
        return instance;
    }

    void SignalWatcher::Listen(
        const std::set<int> &signals,
        BaseEventLoop *loop,
        absl::AnyInvocable<void()> &handler
    ) {
        // TODO: loop/handler 的回调分发后续实现；签名中的 absl::AnyInvocable 届时改为 && sink 并 std::move 存入成员。

        for (const int code: signals) {
            const auto pending = SignalMapping(code);
            if (pending == PendingSignal::kNone) {
                SPDLOG_WARN("Listen skips unsupported signal code[{}]", code);
                continue;
            }

            listening_.insert(pending);
        }
    }

    void SignalWatcher::Install() {
        std::call_once(install_once_, [this] {
#if defined(_WIN32) || defined(_WIN64)
            if (listening_.empty()) {
                return;
            }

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

            // 直接遍历监听集合，find 反查原生码后安装；集合外的信号保持系统默认处置。
            for (const auto pending: listening_) {
                const auto it = kSignals.find(pending);
                if (::sigaction(it->second, &action, nullptr) != 0) {
                    SPDLOG_WARN("Install signal handler for [{}] failed, error[{}]", it->second, errno);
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
