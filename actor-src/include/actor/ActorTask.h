#pragma once

#include <concepts>
#include <coroutine>
#include <exception>
#include <functional>
#include <optional>
#include <type_traits>
#include <utility>

namespace uranus::actor {

    using std::coroutine_handle;
    using std::exception_ptr;

    class ActorShell;

    namespace detail {
        /** 根协程结束回调，由 CoroutineActorShell::Spawn 注入；回调负责销毁协程帧 */
        using RootDoneCallback = void (*)(void *ctx, coroutine_handle<> handle, exception_ptr error);

        template<class T>
        struct ActorPromiseReturn {
            void return_value(T value) {
                result.emplace(std::move(value));
            }

            std::optional<T> result;
        };

        template<>
        struct ActorPromiseReturn<void> {
            void return_void() {
            }
        };
    }

    /**
     * Actor 协程的返回类型。
     * 惰性启动：调用协程函数只创建协程帧，由 CoroutineActorShell::Spawn 作为根协程启动，
     * 或在其他协程中 co_await 时启动；子协程结束时对称转移回等待它的父协程，
     * 未捕获的异常在父协程的 co_await 处重新抛出，根协程的异常交由 shell 处理。
     */
    template<class T = void>
    class ActorTask final {

    public:
        struct promise_type;

        struct FinalAwaiter {
            [[nodiscard]] bool await_ready() const noexcept;
            coroutine_handle<> await_suspend(coroutine_handle<promise_type> self) noexcept;
            void await_resume() const noexcept;
        };

        struct promise_type : detail::ActorPromiseReturn<T> {
            promise_type();

            ActorTask get_return_object();

            std::suspend_always initial_suspend() noexcept;
            FinalAwaiter final_suspend() noexcept;

            void unhandled_exception();

            /** 等待本协程的父协程；为空表示根协程或尚未被等待 */
            coroutine_handle<> continuation;

            detail::RootDoneCallback root_done;
            void *root_ctx;

            /** 所属 shell：由 Spawn 写入根协程，子协程被 co_await 时从父协程继承 */
            ActorShell *shell;

            exception_ptr error;
        };

        ActorTask(ActorTask &&rhs) noexcept;
        ActorTask &operator=(ActorTask &&rhs) noexcept;

        ActorTask(const ActorTask &) = delete;
        ActorTask &operator=(const ActorTask &) = delete;

        ~ActorTask();

        /** 交出协程帧所有权，供 shell 作为根协程托管 */
        [[nodiscard]] coroutine_handle<promise_type> Release() noexcept;

        [[nodiscard]] bool await_ready() const noexcept;
        template<class Promise>
        coroutine_handle<> await_suspend(coroutine_handle<Promise> caller) noexcept;
        T await_resume();

    private:
        explicit ActorTask(coroutine_handle<promise_type> handle);

        coroutine_handle<promise_type> handle_;
    };

    /**
     * 在 ActorTask 协程中取得所属 shell，不挂起。
     * T 为 ActorShell 时直接返回；否则 dynamic_cast，类型不匹配时为 nullptr。
     */
    template<class T = ActorShell>
    class CoroutineShellAwaiter final {

    public:
        CoroutineShellAwaiter();

        [[nodiscard]] bool await_ready() const noexcept;
        template<class Promise>
        bool await_suspend(coroutine_handle<Promise> handle) noexcept;
        T *await_resume() const noexcept;

    private:
        T *shell_;
    };

    /** 用法：auto *shell = co_await GetCoroutineShell<ServiceShell>(); */
    template<class T = ActorShell>
    CoroutineShellAwaiter<T> GetCoroutineShell();

    template<class T>
    bool ActorTask<T>::FinalAwaiter::await_ready() const noexcept {
        return false;
    }

    template<class T>
    coroutine_handle<> ActorTask<T>::FinalAwaiter::await_suspend(coroutine_handle<promise_type> self) noexcept {
        auto &promise = self.promise();
        if (promise.continuation)
            return promise.continuation;

        // 根协程：回调会销毁协程帧，调用之后不能再访问 promise 及本 awaiter
        if (const auto callback = promise.root_done; callback != nullptr) {
            callback(promise.root_ctx, self, promise.error);
        }
        return std::noop_coroutine();
    }

    template<class T>
    void ActorTask<T>::FinalAwaiter::await_resume() const noexcept {
    }

    template<class T>
    ActorTask<T>::promise_type::promise_type()
        : continuation(nullptr),
          root_done(nullptr),
          root_ctx(nullptr),
          shell(nullptr),
          error(nullptr) {
    }

    template<class T>
    ActorTask<T> ActorTask<T>::promise_type::get_return_object() {
        return ActorTask(coroutine_handle<promise_type>::from_promise(*this));
    }

    template<class T>
    std::suspend_always ActorTask<T>::promise_type::initial_suspend() noexcept {
        return {};
    }

    template<class T>
    typename ActorTask<T>::FinalAwaiter ActorTask<T>::promise_type::final_suspend() noexcept {
        return {};
    }

    template<class T>
    void ActorTask<T>::promise_type::unhandled_exception() {
        error = std::current_exception();
    }

    template<class T>
    ActorTask<T>::ActorTask(coroutine_handle<promise_type> handle)
        : handle_(handle) {
    }

    template<class T>
    ActorTask<T>::ActorTask(ActorTask &&rhs) noexcept
        : handle_(std::exchange(rhs.handle_, nullptr)) {
    }

    template<class T>
    ActorTask<T> &ActorTask<T>::operator=(ActorTask &&rhs) noexcept {
        if (this != &rhs) {
            if (handle_)
                handle_.destroy();
            handle_ = std::exchange(rhs.handle_, nullptr);
        }
        return *this;
    }

    template<class T>
    ActorTask<T>::~ActorTask() {
        if (handle_)
            handle_.destroy();
    }

    template<class T>
    coroutine_handle<typename ActorTask<T>::promise_type> ActorTask<T>::Release() noexcept {
        return std::exchange(handle_, nullptr);
    }

    template<class T>
    bool ActorTask<T>::await_ready() const noexcept {
        return false;
    }

    template<class T>
    template<class Promise>
    coroutine_handle<> ActorTask<T>::await_suspend(coroutine_handle<Promise> caller) noexcept {
        // 惰性启动，子协程开始执行前即已继承所属 shell
        if constexpr (requires (Promise &p) { p.shell; }) {
            handle_.promise().shell = caller.promise().shell;
        }
        handle_.promise().continuation = caller;
        return handle_;
    }

    template<class T>
    T ActorTask<T>::await_resume() {
        auto &promise = handle_.promise();
        if (promise.error)
            std::rethrow_exception(promise.error);

        if constexpr (!std::is_void_v<T>) {
            return std::move(*promise.result);
        }
    }

    template<class T>
    CoroutineShellAwaiter<T>::CoroutineShellAwaiter()
        : shell_(nullptr) {
    }

    template<class T>
    bool CoroutineShellAwaiter<T>::await_ready() const noexcept {
        return false;
    }

    template<class T>
    template<class Promise>
    bool CoroutineShellAwaiter<T>::await_suspend(coroutine_handle<Promise> handle) noexcept {
        static_assert(requires (Promise &p) { p.shell; }, "GetCoroutineShell can only be awaited in ActorTask coroutine");

        if constexpr (std::is_same_v<T, ActorShell>) {
            shell_ = handle.promise().shell;
        } else {
            shell_ = dynamic_cast<T *>(handle.promise().shell);
        }

        // 不挂起，立即继续执行
        return false;
    }

    template<class T>
    T *CoroutineShellAwaiter<T>::await_resume() const noexcept {
        return shell_;
    }

    template<class T>
    CoroutineShellAwaiter<T> GetCoroutineShell() {
        return {};
    }
}
