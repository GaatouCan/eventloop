#include "actor/async/Awaitable.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    namespace detail {
        // BasePromise::BasePromise()
        //     : shell_(nullptr),
        //       continuation_(std::noop_coroutine()) {
        // }
        //
        // BasePromise::BasePromise(AsyncActorShell *shell)
        //     : shell_(shell) {
        // }
        //
        // suspend_always BasePromise::initial_suspend() noexcept {
        //     return {};
        // }

        // DetachedCoroutine::DetachedPromise::DetachedPromise(AsyncActorShell *owner, Awaitable<> &) noexcept
        //     : shell(owner) {
        // }
        //
        // bool DetachedCoroutine::DetachedPromise::InitialAwaiter::await_suspend(coroutine_handle<DetachedPromise> coro) noexcept {
        //     coro.promise().shell->emplaceCoroutineHandle(coro);
        //     return false;
        // }
        //
        // void DetachedCoroutine::DetachedPromise::InitialAwaiter::await_resume() noexcept {
        // }
        //
        // void DetachedCoroutine::DetachedPromise::FinalAwaiter::await_suspend(
        //     coroutine_handle<DetachedPromise> coro) noexcept {
        //     coro.promise().shell->eraseCoroutineHandle(coro);
        // }
        //
        // void DetachedCoroutine::DetachedPromise::FinalAwaiter::await_resume() noexcept {
        // }
        //
        // DetachedCoroutine::DetachedPromise::InitialAwaiter DetachedCoroutine::DetachedPromise::initial_suspend() noexcept {
        //     return {};
        // }
        //
        // DetachedCoroutine::DetachedPromise::FinalAwaiter DetachedCoroutine::DetachedPromise::final_suspend() noexcept {
        //     return {};
        // }
        //
        // void DetachedCoroutine::DetachedPromise::return_void() noexcept {
        // }
        //
        // void DetachedCoroutine::DetachedPromise::unhandled_exception() noexcept {
        //     // TODO:
        // }
        //
        // DetachedCoroutine DetachedCoroutine::DetachedPromise::get_return_object() noexcept {
        //     return {coroutine_handle<DetachedPromise>::from_promise(*this)};
        // }

        // void BasePromise::unhandled_exception() noexcept {
        //     exception_ = std::current_exception();
        // }
    }
}
