#include "actor/async/Awaitable.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    // namespace detail {
    //     coroutine_handle<> Promise<void>::FinalAwaiter::await_suspend(const coroutine_handle<Promise> coro) noexcept {
    //         return coro.promise().continuation_;
    //     }
    //
    //     void Promise<void>::FinalAwaiter::await_resume() noexcept {
    //     }
    //
    //     Promise<void>::FinalAwaiter Promise<void>::final_suspend() noexcept {
    //         return {};
    //     }
    //
    //     Awaitable<> Promise<void>::get_return_object() noexcept {
    //         return Awaitable{coroutine_handle<Promise>::from_promise(*this)};
    //     }
    //
    //     void Promise<void>::unhandled_exception() noexcept {
    //         exception_ = std::current_exception();
    //     }
    //
    //     void Promise<void>::return_void() noexcept {
    //     }
    //
    //     void Promise<void>::result() {
    //         if (exception_ != nullptr) [[unlikely]] {
    //             std::rethrow_exception(exception_);
    //         }
    //     }
    // }
}
