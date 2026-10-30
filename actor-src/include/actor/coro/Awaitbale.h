#pragma once

#include "actor/actor.export.h"

#include <concepts>
#include <coroutine>
#include <exception>
#include <functional>
#include <optional>
#include <utility>
#include <absl/functional/any_invocable.h>
#include <common/noncopy.h>

namespace uranus::actor {

    using std::coroutine_handle;
    using std::exception_ptr;
    using std::optional;
    using std::suspend_always;
    using std::suspend_never;
    using absl::AnyInvocable;

    class CoroutineActorShell;

    template<class T>
    class Awaitable;

    namespace detail {

        using CancellationFunctor = AnyInvocable<void()>;
        using CompletionFunctor = AnyInvocable<void()>;


        class AwaitableFrameBase;

        class ACTOR_API AwaitableThread final {

            friend class AwaitableFrameBase;
            friend class uranus::actor::CoroutineActorShell;

        public:
            AwaitableThread() = delete;

            AwaitableThread(CoroutineActorShell *shell, int64_t id, Awaitable<void> &&task);
            ~AwaitableThread();

            DISABLE_COPY_MOVE(AwaitableThread)

            [[nodiscard]] int64_t GetThreadID() const noexcept;

            [[nodiscard]] bool IsPumping() const noexcept;
            [[nodiscard]] bool IsFinished() const noexcept;

            void Pump();

            void PopFrame(const AwaitableFrameBase *frame);

        private:
            CoroutineActorShell * const shell_;
            const int64_t id_;
            AwaitableFrameBase *bottom_;
            AwaitableFrameBase *top_;
            bool pumping_;
        };

        template<class T>
        struct CurrentCoroutineActorShell {
            constexpr CurrentCoroutineActorShell() noexcept = default;
        };


        class ACTOR_API AwaitableFrameBase {

            friend class AwaitableThread;
            friend class uranus::actor::CoroutineActorShell;

            template<class T>
            friend class uranus::actor::Awaitable;

        public:
            DISABLE_COPY_MOVE(AwaitableFrameBase)

            suspend_always initial_suspend() noexcept;
            suspend_always final_suspend() noexcept;
            void unhandled_exception() noexcept;

            // 只放行本协程体系的等待对象，避免绕开 Pump 的栈管理。
            template<class U>
            Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
                return awaitable;
            }

            template<class U>
            Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
                return std::move(awaitable);
            }

            template<class T>
            auto await_transform(CurrentCoroutineActorShell<T>) noexcept {
                static_assert(std::derived_from<T, CoroutineActorShell>);

                struct Result {
                    AwaitableFrameBase *frame;

                    [[nodiscard]] bool await_ready() const noexcept {
                        return true;
                    }

                    void await_suspend(coroutine_handle<>) noexcept {}

                    T *await_resume() const noexcept {
                        if constexpr (std::is_same_v<T, CoroutineActorShell>) {
                            return frame->thread_->shell_;
                        }
                        return dynamic_cast<T *>(frame->thread_->shell_);
                    }
                };

                return Result{this};
            }

            template<class Fn>
            requires std::invocable<Fn &, AwaitableFrameBase *> && std::same_as<std::invoke_result_t<Fn &, AwaitableFrameBase *>, void>
            auto await_transform(Fn func) {
                struct Result {
                    Fn func;
                    AwaitableFrameBase *frame;

                    [[nodiscard]] bool await_ready() const noexcept {
                        return false;
                    }

                    void await_suspend(coroutine_handle<>) {
                        std::invoke(func, frame);
                    }

                    void await_resume() const noexcept {}
                };

                return Result{
                    .func = std::move(func),
                    .frame = this
                };
            }

            void PushFrame(AwaitableFrameBase *parent) noexcept;

            template<class RetType, class Func, class... Args>
            void Initiate(Func &init, Args &... args);

        protected:
            AwaitableFrameBase();
            virtual ~AwaitableFrameBase();

            AwaitableThread *thread_;
            AwaitableFrameBase *caller_;
            coroutine_handle<> coro_;
            exception_ptr exception_;

            CancellationFunctor cancel_cb_;
            CompletionFunctor complete_cb_;
        };

        template<class T>
        class AwaitableFrame final : public AwaitableFrameBase {
        public:
            AwaitableFrame();

            Awaitable<T> get_return_object() noexcept;

            template<class U = T>
            void return_value(U &&value);

            T Get();

        private:
            optional<T> result_;
        };

        template<>
        class AwaitableFrame<void> final : public AwaitableFrameBase {
        public:
            Awaitable<void> get_return_object() noexcept;

            void return_void() noexcept {}

            void Get();
        };
    }

    template<class T>
    class Awaitable final {

        friend class detail::AwaitableFrame<T>;
        friend class detail::AwaitableThread;

    public:
        using promise_type = detail::AwaitableFrame<T>;

        DISABLE_COPY(Awaitable)

        Awaitable(Awaitable &&other) noexcept;
        Awaitable &operator=(Awaitable &&other) noexcept;

        ~Awaitable();

        [[nodiscard]] bool await_ready() const noexcept;

        template<class U>
        void await_suspend(coroutine_handle<detail::AwaitableFrame<U>> caller) noexcept;

        T await_resume();

    private:
        explicit Awaitable(detail::AwaitableFrame<T> *frame) noexcept;

    private:
        detail::AwaitableFrame<T> *frame_;
    };

    template<class R>
    class CompletionHandle final {

        friend class detail::AwaitableFrameBase;

    public:
        [[nodiscard]] CoroutineActorShell *GetActorShell() const noexcept;
        [[nodiscard]] int64_t GetFrameKey() const noexcept;

        void Cancel() const;

        void Dispatch() const requires std::is_void_v<R>;

        template<class U>
        requires (!std::is_void_v<R> && std::constructible_from<R, U>)
        void Dispatch(U &&value) const;

        bool OnCancel(detail::CancellationFunctor &&func) const;
        bool OnComplete(detail::CompletionFunctor &&func) const;

    private:
        CompletionHandle(CoroutineActorShell *shell, int64_t key) noexcept;

        CoroutineActorShell *shell_;
        int64_t key_;
    };

    template<class RetType, class Func, class... Args>
    requires std::invocable<Func, CompletionHandle<RetType>, Args...>
    Awaitable<RetType> AsyncInitiate(Func init, Args... args) {
        // 参数由当前协程帧按值持有，内部仅引用，实际发起时再移动。
        co_await [&](detail::AwaitableFrameBase *frame) {
            frame->Initiate<RetType>(init, args...);
        };

        std::unreachable();
    }
}
