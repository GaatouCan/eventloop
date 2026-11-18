#include "actor/async/AsyncActorShell.h"
#include "actor/async/detail/Detached.h"

namespace uranus::actor::async {
    namespace detail {
        coroutine_handle<> Promise<void>::FinalAwaiter::await_suspend(coroutine_handle<Promise> h) noexcept {
            // auto &promise = h.promise();
            // if (promise.root_) {
            //     promise.shell_->eraseCoroutineHandle(h);
            // }
            return h.promise().continuation_;
        }

        void Promise<void>::FinalAwaiter::await_resume() noexcept {

        }

        Promise<void>::Promise()
            : shell_(nullptr),
              root_(false){
        }

        Awaitable<> Promise<void>::get_return_object() {
            return Awaitable{coroutine_handle<Promise>::from_promise(*this)};
        }

        suspend_always Promise<void>::initial_suspend() noexcept {
            return {};
        }

        Promise<void>::FinalAwaiter Promise<void>::final_suspend() noexcept {
            if (root_) {
                shell_->eraseCoroutineHandle(coroutine_handle<Promise>::from_promise(*this));
            }
            return {root_};
        }

        void Promise<void>::unhandled_exception() noexcept {
            exception_ = std::current_exception();
        }

        void Promise<void>::return_void() noexcept {
        }

        void Promise<void>::result() {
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

    void AsyncActorShell::spawnCoroutine(Awaitable<> &&coro) {
        const auto handle = coro.coro_;
        auto &promise = handle.promise();

        promise.shell_ = this;
        promise.root_ = true;

        this->emplaceCoroutineHandle(handle);
        coro.coro_ = nullptr;

        handle.resume();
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
