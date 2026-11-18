// #include "actor/async/detail/Detached.h"
// #include "actor/async/AsyncActorShell.h"
//
// namespace uranus::actor::async::detail {
//     DetachedPromise::InitialAwaiter DetachedPromise::initial_suspend() noexcept {
//         return {};
//     }
//
//     DetachedPromise::FinalAwaiter DetachedPromise::final_suspend() noexcept {
//         return {};
//     }
//
//     void DetachedPromise::return_void() noexcept {
//     }
//
//     void DetachedPromise::unhandled_exception() noexcept {
//         exception_ = std::current_exception();
//     }
//
//     void DetachedPromise::result() {
//         if (exception_ != nullptr) [[unlikely]] {
//             std::rethrow_exception(exception_);
//         }
//     }
//
//     Detached DetachedPromise::get_return_object() {
//         return Detached{coroutine_handle<DetachedPromise>::from_promise(*this)};
//     }
//
//     Detached::Detached(coroutine_handle<DetachedPromise> handle) noexcept
//         : handle_(handle) {
//     }
//
//     bool DetachedPromise::InitialAwaiter::await_suspend(coroutine_handle<DetachedPromise> handle) noexcept {
//         handle.promise().shell_->emplaceCoroutineHandle(handle);
//         return false;
//     }
//
//     void DetachedPromise::InitialAwaiter::await_resume() const noexcept {
//     }
//
//     bool DetachedPromise::FinalAwaiter::await_suspend(coroutine_handle<DetachedPromise> handle) noexcept {
//         handle.promise().shell_->eraseCoroutineHandle(handle);
//         return false;
//     }
//
//     void DetachedPromise::FinalAwaiter::await_resume() const noexcept {
//     }
// }
