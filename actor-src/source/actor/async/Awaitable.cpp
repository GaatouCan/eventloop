#include "actor/async/Awaitable.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    namespace detail {
        BasePromise::BasePromise()
            : shell_(nullptr),
              continuation_(std::noop_coroutine()) {
        }

        suspend_always BasePromise::initial_suspend() noexcept {
            return {};
        }

        void DetachedCoroutine::promise_type::InitialAwaiter::await_suspend(coroutine_handle<promise_type> coro) noexcept {
            coro.promise().shell->emplaceCoroutineHandle(coro);
        }

        void DetachedCoroutine::promise_type::InitialAwaiter::await_resume() noexcept {

        }

        void DetachedCoroutine::promise_type::FinalAwaiter::await_suspend(coroutine_handle<promise_type> coro) noexcept {
            coro.promise().shell->eraseCoroutineHandle(coro);
        }

        void DetachedCoroutine::promise_type::FinalAwaiter::await_resume() noexcept {

        }

        DetachedCoroutine::promise_type::InitialAwaiter DetachedCoroutine::promise_type::initial_suspend() noexcept {
            return {};
        }

        DetachedCoroutine::promise_type::FinalAwaiter DetachedCoroutine::promise_type::final_suspend() noexcept {
            return {};
        }

        void DetachedCoroutine::promise_type::return_void() noexcept {
        }

        void DetachedCoroutine::promise_type::unhandled_exception() noexcept {
            // TODO:
        }

        DetachedCoroutine DetachedCoroutine::promise_type::get_return_object() noexcept {
            return {coroutine_handle<promise_type>::from_promise(*this)};
        }

        // void BasePromise::unhandled_exception() noexcept {
        //     exception_ = std::current_exception();
        // }
    }
}
