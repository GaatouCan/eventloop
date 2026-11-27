#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncErrorCode.h"

namespace uranus::actor::async {

    using std::exception_ptr;

    namespace {
        class Detached;

        class DetachedPromise final : public ActorShellObject {

        public:
            struct InitialAwaiter final {
                [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
                bool await_suspend(coroutine_handle<DetachedPromise> handle) noexcept;
                constexpr void await_resume() const noexcept {}
            };

            struct FinalAwaiter final {
                [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
                bool await_suspend(coroutine_handle<DetachedPromise> handle) noexcept;
                constexpr void await_resume() const noexcept {}
            };

            DetachedPromise() = delete;

            template<class T = void>
            DetachedPromise(AsyncActorShell *shell, Awaitable<T> &)
                : shell_(shell) {
            }

            Detached get_return_object() noexcept;

            constexpr InitialAwaiter initial_suspend() noexcept { return {}; }
            constexpr FinalAwaiter final_suspend() noexcept { return {}; }

            constexpr void return_void() noexcept {}
            void unhandled_exception() noexcept;
            void result();

            template<class U>
            constexpr Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
                return awaitable;
            }

            template<class U>
            constexpr Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
                return std::move(awaitable);
            }

        public:
            AsyncActorShell *shell_;
            coroutine_handle<> continuation_;

        private:
            exception_ptr exception_;
        };

        class Detached final {

        public:
            using promise_type = DetachedPromise;

            Detached() = delete;

            explicit constexpr Detached(coroutine_handle<promise_type> coro) noexcept
                : coro_(coro) {
            }

        private:
            coroutine_handle<promise_type> coro_;
        };

        bool DetachedPromise::InitialAwaiter::await_suspend(coroutine_handle<DetachedPromise> handle) noexcept {
            handle.promise().shell_->emplaceCoroutineHandle(handle);
            return false;
        }

        bool DetachedPromise::FinalAwaiter::await_suspend(coroutine_handle<DetachedPromise> handle) noexcept {
            handle.promise().shell_->eraseCoroutineHandle(handle);
            return false;
        }

        Detached DetachedPromise::get_return_object() noexcept {
            return Detached{coroutine_handle<DetachedPromise>::from_promise(*this)};
        }

        void DetachedPromise::unhandled_exception() noexcept {
            exception_ = std::current_exception();
        }

        void DetachedPromise::result() {
            if (exception_) [[unlikely]] {
                std::rethrow_exception(exception_);
            }
        }
    }

    AsyncActorShell::AsyncActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
    }

    AsyncActorShell::~AsyncActorShell() {
    }

    AsyncOperate *AsyncActorShell::findAsyncOperate(const int64_t id) const {
        const auto it = operateMap_.find(id);
        return it != operateMap_.end() ? it->second.get() : nullptr;
    }

    void AsyncActorShell::releaseAsyncOperate(int64_t id) {
        if (operateMap_.erase(id) > 0) {
            idAlloc_.recycleID(id);
        }
    }

    void AsyncActorShell::discardAsyncOperate(const int64_t id) {
        if (operateMap_.erase(id) > 0) {
            discardSet_.insert(id);
        }
    }

    void AsyncActorShell::recycleOperateID(const int64_t id) {
        if (discardSet_.erase(id) > 0) {
            idAlloc_.recycleID(id);
        }
    }

    void AsyncActorShell::spawnCoroutine(Awaitable<> coro) {
        if (!inLoopThread()) {
            runInThread([this, coro = std::move(coro)]() mutable {
                spawnCoroutine(std::move(coro));
            });
            return;
        }

        if (isTerminated())
            return;

        auto launch = [](AsyncActorShell *shell, Awaitable<> await) static -> Detached {
            try {
                co_await std::move(await);
            } catch (std::exception &e) {
                shell->pipeline()->fireException(e);
            }
        };

        [[maybe_unused]] auto detached = launch(this, std::move(coro));
    }

    void AsyncActorShell::emplaceCoroutineHandle(coroutine_handle<> handle) {
        coros_.emplace(handle);
    }

    void AsyncActorShell::eraseCoroutineHandle(const coroutine_handle<> handle) {
        coros_.erase(handle);
    }

    void AsyncActorShell::dispose() {
        for (auto &op: operateMap_ | std::views::values) {
            if (op != nullptr) {
                op->cancel(AsyncErrorCode::kShellShutdown);
            }
        }
        operateMap_.clear();

        while (!coros_.empty()) {
            const auto it = coros_.begin();
            const auto handle = *it;
            coros_.erase(it);
            handle.destroy();
        }

        AbstractActorShell::dispose();
    }

    void AsyncActorShell::handleExecutable(Envelope &&evl) noexcept {
        AbstractActorShell::handleExecutable(std::move(evl));
    }
}
