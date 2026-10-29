#pragma once

#include "actor/actor.export.h"

#include <concepts>
#include <functional>
#include <coroutine>
#include <cstdint>
#include <exception>
#include <optional>
#include <utility>
#include <common/noncopy.h>

namespace uranus::actor {
    using std::coroutine_handle;

    class AwaitableThread;
    class CoroutineActorShell;

    template<class T>
    class Awaitable;

    namespace detail {
        /**
         * 协程帧的非模板部分：记录所属的协程线程、调用方帧以及未处理的异常。
         * 帧之间以 caller_ 串成调用栈，栈顶由 AwaitableThread 持有并负责恢复。
         */
        class ACTOR_API AwaitableFrameBase {

            friend class uranus::actor::AwaitableThread;
            friend class uranus::actor::CoroutineActorShell;

            template<class>
            friend class uranus::actor::Awaitable;

        public:
            DISABLE_COPY_MOVE(AwaitableFrameBase)

            /** 惰性启动：被 co_await 或 Spawn 后才由 AwaitableThread 恢复执行 */
            std::suspend_always initial_suspend() noexcept {
                return {};
            }

            /** 弹出当前帧，交还给 Pump 恢复调用方；帧本身由持有它的 Awaitable 销毁 */
            std::suspend_always final_suspend() noexcept;

            void unhandled_exception() noexcept;

            // 只放行 Awaitable 与 AsyncInitiate 的挂起操作，其他等待器会绕开 Pump 的栈管理，直接编译失败
            template<class U>
            Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
                return awaitable;
            }

            template<class U>
            Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
                return std::move(awaitable);
            }

            // 将约定签名的发起函数适配为内部等待器。
            template<class F>
            requires std::invocable<F &, AwaitableFrameBase *> &&
                     std::same_as<std::invoke_result_t<F &, AwaitableFrameBase *>, void>
            auto await_transform(F function) {
                struct Operation {
                    F function_;
                    AwaitableFrameBase *frame_;

                    bool await_ready() const noexcept { return false; }

                    void await_suspend(coroutine_handle<>) {
                        std::invoke(function_, frame_);
                    }

                    void await_resume() const noexcept {}
                };
                return Operation{std::move(function), this};
            }

            // 定义在 AsyncInitiate.inl，需要完整的 shell 与完成句柄类型。
            template<class R, class F>
            void Initiate(F &init);

        protected:
            AwaitableFrameBase();
            // Dispatch 需要通过 dynamic_cast 还原具体的帧类型
            virtual ~AwaitableFrameBase();

            AwaitableThread *thread_;
            AwaitableFrameBase *caller_;
            coroutine_handle<> coro_;
            std::exception_ptr exception_;
        };

        template<class T>
        class AwaitableFrame final : public AwaitableFrameBase {
        public:
            AwaitableFrame();

            Awaitable<T> get_return_object() noexcept;

            // 默认模板实参使 co_return {...} 也能匹配
            template<class U = T>
            void return_value(U &&value);

            T Get();

        private:
            std::optional<T> result_;
        };

        template<>
        class AwaitableFrame<void> final : public AwaitableFrameBase {
        public:
            Awaitable<void> get_return_object() noexcept;

            void return_void() noexcept {
            }

            void Get();
        };
    }

    /**
     * 协程函数的返回类型，同时作为等待器。
     * 持有子协程帧的所有权，只能在 Awaitable 协程内被 co_await，
     * 或交给 CoroutineActorShell::Spawn 作为一条协程线程的入口。
     */
    template<class T>
    class Awaitable final {

        friend class detail::AwaitableFrame<T>;
        friend class AwaitableThread;

    public:
        using promise_type = detail::AwaitableFrame<T>;

        DISABLE_COPY(Awaitable)

        Awaitable(Awaitable &&other) noexcept;
        Awaitable &operator=(Awaitable &&other) noexcept;

        ~Awaitable();

        [[nodiscard]] bool await_ready() const noexcept;

        template<class U>
        void await_suspend(coroutine_handle<detail::AwaitableFrame<U> > caller) noexcept;

        T await_resume();

    private:
        explicit Awaitable(coroutine_handle<promise_type> frame) noexcept;

        coroutine_handle<promise_type> frame_;
    };
}

#include "actor/coro/internal/Awaitable.inl"
