#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    namespace detail {
        Promise<void>::Promise()
            : shell_(nullptr) {
        }

        Awaitable<> Promise<void>::get_return_object() {
            return Awaitable{coroutine_handle<Promise>::from_promise(*this)};
        }

        void Promise<void>::unhandled_exception() noexcept {
            exception_ = std::current_exception();
        }

        void Promise<void>::result() {
            if (exception_) [[unlikely]] {
                std::rethrow_exception(exception_);
            }
        }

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
        auto launch = [](AsyncActorShell *shell, Awaitable<> await) static -> detail::Detached {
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
