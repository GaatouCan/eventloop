// #pragma once
//
// #include "actor/actor.export.h"
//
// #include <coroutine>
// #include <utility>
// #include <common/noncopy.h>
//
// namespace uranus::actor::async {
//     class AsyncActorShell;
//
//     template<class T>
//     class Awaitable;
// }
//
// namespace uranus::actor::async::detail {
//
//     using std::coroutine_handle;
//     using std::suspend_always;
//     using std::suspend_never;
//
//     template<class T>
//         struct CurrentActorShell {
//         constexpr CurrentActorShell() noexcept = default;
//     };
//
//     class ACTOR_API BasePromise {
//     public:
//         BasePromise();
//
//         explicit BasePromise(AsyncActorShell *shell);
//
//         DISABLE_COPY_MOVE(BasePromise)
//
//         suspend_always initial_suspend() noexcept;
//
//         template<class U>
//         Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
//             return awaitable;
//         }
//
//         template<class U>
//         Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
//             return std::move(awaitable);
//         }
//
//         template<class T>
//         auto await_transform(CurrentActorShell<T>) noexcept {
//             static_assert(std::derived_from<T, AsyncActorShell>);
//
//             struct Result final {
//                 BasePromise *promise;
//                 bool await_ready() noexcept { return true; }
//                 void await_suspend(coroutine_handle<>) noexcept {}
//                 T *await_resume() noexcept {
//                     if constexpr (std::is_same_v<T, AsyncActorShell>) {
//                         return promise->shell_;
//                     }
//                     return dynamic_cast<T *>(promise->shell_);
//                 }
//             };
//
//             return Result{this};
//         }
//
//         template<class Fn>
//         requires std::invocable<Fn &, BasePromise *> && std::same_as<std::invoke_result_t<Fn &, BasePromise *>, void>
//         auto await_transform(Fn func) {
//             struct Result {
//                 Fn func;
//                 BasePromise *promise;
//
//                 [[nodiscard]] bool await_ready() const noexcept {
//                     return false;
//                 }
//
//                 void await_suspend(coroutine_handle<>) {
//                     std::invoke(func, promise);
//                 }
//
//                 void await_resume() const noexcept {
//                 }
//             };
//
//             return Result{
//                 .func = std::move(func),
//                 .promise = this
//             };
//         }
//
//     public:
//         AsyncActorShell *shell_;
//         coroutine_handle<> continuation_;
//     };
// }
