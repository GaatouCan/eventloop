#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/TickTimer.h"
#include "actor/async/RemoteSessionService.h"

namespace uranus::actor::async {
    // namespace {
    //     class Detached;
    //
    //     class DetachedPromise final {
    //
    //     public:
    //         struct InitialAwaiter final {
    //             [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
    //             bool await_suspend(coroutine_handle<DetachedPromise> handle);
    //             constexpr void await_resume() const noexcept {}
    //         };
    //
    //         struct FinalAwaiter final {
    //             [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
    //             bool await_suspend(coroutine_handle<DetachedPromise> handle) noexcept;
    //             constexpr void await_resume() const noexcept {}
    //         };
    //
    //         DetachedPromise() = delete;
    //
    //         template<class T = void>
    //         DetachedPromise(AsyncActorShell *shell, Awaitable<T> &)
    //             : shell_(shell) {
    //         }
    //
    //         Detached get_return_object() noexcept;
    //
    //         constexpr InitialAwaiter initial_suspend() noexcept { return {}; }
    //         constexpr FinalAwaiter final_suspend() noexcept { return {}; }
    //
    //         constexpr void return_void() noexcept {}
    //         void unhandled_exception() noexcept;
    //
    //         template<class U>
    //         constexpr Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
    //             return awaitable;
    //         }
    //
    //         template<class U>
    //         constexpr Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
    //             return std::move(awaitable);
    //         }
    //
    //     public:
    //         AsyncActorShell *shell_;
    //         coroutine_handle<> continuation_;
    //     };
    //
    //     class Detached final {
    //
    //     public:
    //         using promise_type = DetachedPromise;
    //
    //         Detached() = delete;
    //
    //         explicit constexpr Detached(coroutine_handle<promise_type> coro) noexcept
    //             : coro_(coro) {
    //         }
    //
    //     private:
    //         coroutine_handle<promise_type> coro_;
    //     };
    //
    //     bool DetachedPromise::InitialAwaiter::await_suspend(coroutine_handle<DetachedPromise> handle) {
    //         handle.promise().shell_->emplaceCoroutineHandle(handle);
    //         return false;
    //     }
    //
    //     bool DetachedPromise::FinalAwaiter::await_suspend(coroutine_handle<DetachedPromise> handle) noexcept {
    //         handle.promise().shell_->eraseCoroutineHandle(handle);
    //         return false;
    //     }
    //
    //     Detached DetachedPromise::get_return_object() noexcept {
    //         return Detached{coroutine_handle<DetachedPromise>::from_promise(*this)};
    //     }
    //
    //     void DetachedPromise::unhandled_exception() noexcept {
    //         shell_->pipeline()->fireException(std::current_exception());
    //     }
    // }

    // AsyncActorShell::ExecutorAdapter::ExecutorAdapter() noexcept
    //     : shell_(nullptr),
    //       enqueue_(false) {
    // }

    AsyncActorShell::ExecutorAdapter::ExecutorAdapter(AsyncActorShell *shell) noexcept
        : shell_(shell),
          enqueue_(false) {
    }

    AsyncActorShell::ExecutorAdapter::~ExecutorAdapter() = default;

    AsyncActorShell::ExecutorAdapter::ExecutorAdapter(const ExecutorAdapter &rhs) noexcept
        : shell_(rhs.shell_),
          enqueue_(rhs.enqueue_) {
    }

    AsyncActorShell::ExecutorAdapter &AsyncActorShell::ExecutorAdapter::operator=(const ExecutorAdapter &rhs) noexcept {
        if (this != &rhs) {
            shell_ = rhs.shell_;
            enqueue_ = rhs.enqueue_;
        }
        return *this;
    }

    AsyncActorShell::ExecutorAdapter::ExecutorAdapter(ExecutorAdapter &&rhs) noexcept
        : shell_(rhs.shell_),
          enqueue_(rhs.enqueue_) {
        rhs.shell_ = nullptr;
        rhs.enqueue_ = false;
    }

    AsyncActorShell::ExecutorAdapter &AsyncActorShell::ExecutorAdapter::operator=(ExecutorAdapter &&rhs) noexcept {
        if (this != &rhs) {
            shell_ = rhs.shell_;
            enqueue_ = rhs.enqueue_;

            rhs.shell_ = nullptr;
            rhs.enqueue_ = false;
        }
        return *this;
    }

    bool AsyncActorShell::ExecutorAdapter::operator==(const ExecutorAdapter &rhs) const noexcept {
        return enqueue_ == rhs.enqueue_ && shell_ == rhs.shell_;
    }

    blocking_t AsyncActorShell::ExecutorAdapter::query(blocking_t) const noexcept {
        if (enqueue_)
            return asio::execution::blocking.never;
        return asio::execution::blocking.possibly;
    }

    execution_context &AsyncActorShell::ExecutorAdapter::query(context_t) const noexcept {
        return *shell_;
    }

    AsyncActorShell::ExecutorAdapter AsyncActorShell::ExecutorAdapter::require(blocking_t::never_t) const noexcept {
        auto res = *this;
        res.enqueue_ = true;
        return res;
    }

    AsyncActorShell::ExecutorAdapter AsyncActorShell::ExecutorAdapter::require(blocking_t::possibly_t) const noexcept {
        auto res = *this;
        res.enqueue_ = false;
        return res;
    }

    AsyncActorShell *AsyncActorShell::ExecutorAdapter::shell() const noexcept {
        return shell_;
    }

    AsyncActorShell::AsyncActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
        asio::make_service<detail::TickTimerService>(*this);
        asio::make_service<RemoteSessionService>(*this);
    }

    AsyncActorShell::~AsyncActorShell() {
    }

    // AsyncOperate *AsyncActorShell::findAsyncOperate(const int64_t id) const {
    //     const auto it = operateMap_.find(id);
    //     return it != operateMap_.end() ? it->second.get() : nullptr;
    // }
    //
    // void AsyncActorShell::releaseAsyncOperate(int64_t id) {
    //     if (operateMap_.erase(id) > 0) {
    //         idAlloc_.recycleID(id);
    //     }
    // }
    //
    // void AsyncActorShell::discardAsyncOperate(const int64_t id) {
    //     if (operateMap_.erase(id) > 0) {
    //         discardSet_.insert(id);
    //     }
    // }
    //
    // void AsyncActorShell::recycleOperateID(const int64_t id) {
    //     if (discardSet_.erase(id) > 0) {
    //         idAlloc_.recycleID(id);
    //     }
    // }

    // void AsyncActorShell::spawnCoroutine(Awaitable<> coro) {
    //     if (!inLoopThread()) {
    //         runInThread([this, coro = std::move(coro)]() mutable {
    //             spawnCoroutine(std::move(coro));
    //         });
    //         return;
    //     }
    //
    //     if (isTerminated())
    //         return;
    //
    //     auto launch = [](AsyncActorShell *, Awaitable<> await) static -> Detached {
    //         co_await std::move(await);
    //     };
    //
    //     try {
    //         [[maybe_unused]] auto detached = launch(this, std::move(coro));
    //     } catch (...) {
    //         pipeline()->fireException(std::current_exception());
    //     }
    // }
    //
    // void AsyncActorShell::emplaceCoroutineHandle(coroutine_handle<> handle) {
    //     coros_.emplace(handle);
    // }
    //
    // void AsyncActorShell::eraseCoroutineHandle(const coroutine_handle<> handle) {
    //     coros_.erase(handle);
    // }

    AsyncActorShell::ExecutorAdapter AsyncActorShell::get_executor() noexcept {
        return ExecutorAdapter(this);
    }

    void AsyncActorShell::dispose() {
        // for (auto &op: operateMap_ | std::views::values) {
        //     if (op != nullptr) {
        //         op->cancel(AsyncErrorCode::kShellShutdown);
        //     }
        // }
        // operateMap_.clear();

        // while (!coros_.empty()) {
        //     const auto it = coros_.begin();
        //     const auto handle = *it;
        //     coros_.erase(it);
        //     handle.destroy();
        // }

        execution_context::shutdown();
        AbstractActorShell::dispose();
    }

    void AsyncActorShell::handleExecutable(Envelope &&evl) noexcept {
        AbstractActorShell::handleExecutable(std::move(evl));
    }
}
