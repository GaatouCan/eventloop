#include "eventloop/SignalWatcher.h"
#include "eventloop/BaseEventLoop.h"

// #include <atomic>
// #include <chrono>
// #include <csignal>
// #include <spdlog/spdlog.h>
//
// #if defined(_WIN32) || defined(_WIN64)
// #ifndef WIN32_LEAN_AND_MEAN
// #define WIN32_LEAN_AND_MEAN
// #endif
// #ifndef NOMINMAX
// #define NOMINMAX
// #endif
// #include <windows.h>
// #else
// #include <cerrno>
// #endif

namespace uranus::eventloop {
//     namespace {
//         static_assert(std::atomic<int>::is_always_lock_free, "Signal handlers require a lock-free atomic pending signal.");
//         static_assert(std::atomic<uint32_t>::is_always_lock_free, "Signal handlers require a lock-free atomic listening mask.");
//
//         // 位偏移直接使用 SIG* 数值；越界或无信号时返回空掩码。
//         constexpr uint32_t Mask(const int signo) noexcept {
//             return signo > 0 && signo < 32 ? uint32_t{1} << signo : 0u;
//         }
//
// #if defined(_WIN32) || defined(_WIN64)
//         constexpr auto kCleanWaitTimeout = std::chrono::milliseconds{4000};
//
//         // Windows 原生控制台事件 → SIG*；没有对应信号的事件返回 0。
//         constexpr int NativeToSignal(const int code) noexcept {
//             switch (code) {
//                 case CTRL_C_EVENT: return SIGINT;
// #ifdef SIGBREAK
//                 case CTRL_BREAK_EVENT: return SIGBREAK;
// #else
//                 case CTRL_BREAK_EVENT: return 0;
// #endif
//                 case CTRL_CLOSE_EVENT:
//                 case CTRL_LOGOFF_EVENT:
//                 case CTRL_SHUTDOWN_EVENT:
//                     return 0;
//                 default: return -1;
//             }
//         }
//
//         extern "C" void CrtSignalHandler(const int signo) {
//             // CRT 在调用处理器前恢复默认处理，重新安装以支持后续信号。
//             std::signal(signo, &CrtSignalHandler);
//             detail::StorePendingSignal(signo);
//         }
//
//         BOOL WINAPI ConsoleCtrlHandler(const DWORD ctrl_type) {
//             // 未监听的事件返回 FALSE，交还默认处理链。
//             return detail::StorePendingSignal(NativeToSignal(static_cast<int>(ctrl_type)));
//         }
// #else
//         extern "C" void PosixSignalHandler(const int signo) {
//             detail::StorePendingSignal(signo);
//         }
// #endif
//     }
//
//     namespace detail {
//         bool StorePendingSignal(const int signo) noexcept {
//             if (signo < 0)
//                 return false;
//
//             auto *watcher = SignalWatcher::Instance();
//             if ((watcher->listening_.load(std::memory_order_acquire) & Mask(signo)) == 0) {
//                 return false;
//             }
//
//             watcher->signal_.store(signo, std::memory_order_relaxed);
//
// #if defined(_WIN32) || defined(_WIN64)
//             std::unique_lock lock{watcher->clean_mtx_};
//             const bool cleaned = watcher->clean_cv_.wait_for(lock, kCleanWaitTimeout, [watcher] {
//                 return watcher->signal_.load(std::memory_order_relaxed) == 0;
//             });
//             if (!cleaned) {
//                 SPDLOG_WARN("Graceful shutdown not finished within [{}]ms", kCleanWaitTimeout.count());
//             }
// #endif
//             return true;
//         }
//     }
//
//     SignalWatcher::SignalWatcher()
//         : signal_(0), listening_(0u) {
//     }
//
//     SignalWatcher::~SignalWatcher() = default;
//
//     SignalWatcher *SignalWatcher::Instance() {
//         static auto *instance = new SignalWatcher();
//         return instance;
//     }
//
//     void SignalWatcher::Listen(
//         const std::set<int> &signals,
//         BaseEventLoop *loop,
//         AnyInvocable<void()> &&handler
//     ) {
//         std::set<int> registered;
//
//         for (const int code: signals) {
//             if (Mask(code) == 0) {
//                 SPDLOG_WARN("Listen skips out-of-range signal code[{}]", code);
//                 continue;
//             }
//
//             listening_.fetch_or(Mask(code), std::memory_order_release);
//             registered.insert(code);
//         }
//
//         loop->OnConsoleSignal(registered, [handler = std::move(handler)](BaseEventLoop *l) mutable  {
//             std::invoke(handler);
//         });
//     }
//
//     void SignalWatcher::Listen(
//         const std::set<int> &signals,
//         BaseEventLoop *loop,
//         ConsolSignalHandler &&handler
//     ) {
//         std::set<int> registered;
//
//         for (const int code: signals) {
//             if (Mask(code) == 0) {
//                 SPDLOG_WARN("Listen skips out-of-range signal code[{}]", code);
//                 continue;
//             }
//
//             listening_.fetch_or(Mask(code), std::memory_order_release);
//             registered.insert(code);
//         }
//
//         loop->OnConsoleSignal(registered, std::move(handler));
//     }
//
//     void SignalWatcher::Install() {
//         std::call_once(install_once_, [this] {
//             const auto bits = listening_.load(std::memory_order_acquire);
//             if (bits == 0) {
//                 return;
//             }
//
// #if defined(_WIN32) || defined(_WIN64)
//             for (int code = 1; code < 32; ++code) {
//                 if ((bits & Mask(code)) == 0) {
//                     continue;
//                 }
//
//                 if (std::signal(code, &CrtSignalHandler) == SIG_ERR) {
//                     SPDLOG_WARN("Install CRT signal handler for [{}] failed", code);
//                 }
//             }
//
//             if (SetConsoleCtrlHandler(&ConsoleCtrlHandler, TRUE) == FALSE) {
//                 SPDLOG_WARN("Install console control handler failed, error[{}]", GetLastError());
//                 return;
//             }
//             SPDLOG_INFO("Installed process console control handler");
// #elif defined(__APPLE__) || defined(__linux__)
//             struct sigaction action{};
//             action.sa_handler = &PosixSignalHandler;
//             sigemptyset(&action.sa_mask);
//             action.sa_flags = SA_RESTART;
//
//             // 仅为已监听的 SIG* 安装处理器，其他信号保持系统默认处置。
//             for (int code = 1; code < 32; ++code) {
//                 if ((bits & Mask(code)) == 0) {
//                     continue;
//                 }
//
//                 if (::sigaction(code, &action, nullptr) != 0) {
//                     SPDLOG_WARN("Install signal handler for [{}] failed, error[{}]", code, errno);
//                 }
//             }
//             SPDLOG_INFO("Installed process signal handlers");
// #else
//             SPDLOG_WARN("Signal handling is not supported on this platform");
// #endif
//         });
//     }
//
//     int SignalWatcher::GetCurrentSignal() const {
//         return signal_.load(std::memory_order_acquire);
//     }
//
//     void SignalWatcher::CleanCurrentSignal() {
//         {
//             std::lock_guard lock{clean_mtx_};
//             signal_.store(0, std::memory_order_release);
//         }
//         clean_cv_.notify_all();
//     }
}
