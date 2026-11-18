// #pragma once
//
// #include "actor/async/detail/BasePromise.h"
//
// #include <exception>
//
// namespace uranus::actor::async {
//     template<class T>
//     class Awaitable;
// }
//
// namespace uranus::actor::async::detail {
//
//     class Detached;
//
//     class ACTOR_API DetachedPromise final : public BasePromise {
//
//     public:
//         DetachedPromise() = delete;
//
//         template<class T = void>
//         DetachedPromise(AsyncActorShell *shell, Awaitable<T> &)
//             : BasePromise(shell) {
//         }
//
//         struct InitialAwaiter final {
//             [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
//             bool await_suspend(coroutine_handle<DetachedPromise> handle) noexcept;
//             void await_resume() const noexcept;
//         };
//
//         struct FinalAwaiter final {
//             [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
//             bool await_suspend(coroutine_handle<DetachedPromise> handle) noexcept;
//             void await_resume() const noexcept;
//         };
//
//         InitialAwaiter initial_suspend() noexcept;
//         FinalAwaiter final_suspend() noexcept;
//
//         void return_void() noexcept;
//         void unhandled_exception() noexcept;
//         void result();
//
//         Detached get_return_object();
//
//     private:
//         std::exception_ptr exception_;
//     };
//
//     class ACTOR_API Detached final {
//
//     public:
//         using promise_type = DetachedPromise;
//
//         Detached() = delete;
//         explicit Detached(coroutine_handle<DetachedPromise> handle) noexcept;
//
//     private:
//         coroutine_handle<DetachedPromise> handle_;
//     };
// }
