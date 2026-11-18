#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/async/AsyncOperate.h"

#include <coroutine>
#include <exception>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <absl/container/flat_hash_map.h>
#include <absl/container/flat_hash_set.h>
#include <common/IdentAllocator.h>


namespace uranus::actor::async {

    using common::IdentAllocator;
    using absl::flat_hash_map;
    using absl::flat_hash_set;
    using std::unique_ptr;
    using std::weak_ptr;
    using std::make_unique;
    using std::coroutine_handle;

    template<class T>
    class Awaitable;

    class AsyncActorShell;

    namespace detail {

        using std::variant;
        using std::exception_ptr;
        using std::suspend_never;
        using std::suspend_always;

        template<class... Results>
        requires (sizeof...(Results) > 0)
        using CompletionResult = std::conditional_t<sizeof...(Results) == 1,
            std::tuple_element_t<0, std::tuple<Results...>>, std::tuple<Results...>>;

        template<class T>
        struct CurrentAsyncActorShell final {
            constexpr CurrentAsyncActorShell() noexcept = default;
        };

        template<class T>
        class Promise final {

        public:
            Promise();

            DISABLE_COPY_MOVE(Promise)

            Awaitable<T> get_return_object();

            constexpr suspend_always initial_suspend() noexcept { return {}; }
            constexpr auto final_suspend() noexcept;

            template<class V = T>
            void return_value(V &&val) noexcept(std::is_nothrow_constructible_v<T, V&&>) requires std::is_convertible_v<V&&, T> {
                value_.template emplace<T>(std::forward<V>(val));
            }

            void unhandled_exception() noexcept {
                value_.template emplace<exception_ptr>(std::current_exception());
            }

            T & result() & {
                if (std::holds_alternative<exception_ptr>(value_)) [[unlikely]] {
                    std::rethrow_exception(std::get<exception_ptr>(value_));
                }
                assert(std::holds_alternative<T>(value_));
                return std::get<T>(value_);
            }

            T && result() && {
                if (std::holds_alternative<exception_ptr>(value_)) [[unlikely]] {
                    std::rethrow_exception(std::get<exception_ptr>(value_));
                }
                assert(std::holds_alternative<T>(value_));
                return std::move(std::get<T>(value_));
            }

            template<class U>
            constexpr Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
                return awaitable;
            }

            template<class U>
            constexpr Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
                return std::move(awaitable);
            }

            template<class U>
            constexpr auto await_transform(CurrentAsyncActorShell<U>) noexcept {
                struct Result final {
                    Promise *promise;

                    [[nodiscard]] constexpr bool await_ready() const noexcept { return true; }
                    constexpr void await_suspend(coroutine_handle<>) noexcept {}

                    constexpr U *await_resume() noexcept {
                        if constexpr (std::is_same_v<U, AsyncActorShell>) {
                            return promise->shell_;
                        } else {
                            return dynamic_cast<U *>(promise->shell_);
                        }
                    }
                };

                return Result{this};
            }

            template<class Func>
            requires std::invocable<Func &, Promise *> && std::same_as<std::invoke_result_t<Func &, Promise *>, void>
            auto await_transform(Func func) noexcept(std::is_nothrow_move_constructible_v<Func>) {
                struct Result final {
                    Func func;
                    Promise *promise;

                    [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
                    void await_suspend(coroutine_handle<>) {
                        std::invoke(func, promise);
                    }
                    void await_resume() noexcept {}
                };

                return Result{
                    .func = std::move(func),
                    .promise = this
                };
            }

        public:
            AsyncActorShell *shell_;
            coroutine_handle<> continuation_;

        private:
            variant<std::monostate, T, exception_ptr> value_;
        };

        template<>
        class ACTOR_API Promise<void> final {

        public:
            struct FinalAwaiter final {
                [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
                coroutine_handle<> await_suspend(coroutine_handle<Promise> h) noexcept {
                    return h.promise().continuation_;
                }
                constexpr void await_resume() noexcept {}
            };

            Promise();

            DISABLE_COPY_MOVE(Promise)

            Awaitable<void> get_return_object();

            constexpr suspend_always initial_suspend() noexcept { return {}; }
            constexpr FinalAwaiter final_suspend() noexcept { return {}; }

            void unhandled_exception() noexcept;
            constexpr void return_void() noexcept {}
            void result();

            template<class U>
            constexpr Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
                return awaitable;
            }

            template<class U>
            constexpr Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
                return std::move(awaitable);
            }

            template<class U>
            constexpr auto await_transform(CurrentAsyncActorShell<U>) noexcept {
                struct Result final {
                    Promise *promise;

                    [[nodiscard]] constexpr bool await_ready() const noexcept { return true; }
                    constexpr void await_suspend(coroutine_handle<>) noexcept {}

                    constexpr U *await_resume() noexcept {
                        if constexpr (std::is_same_v<U, AsyncActorShell>) {
                            return promise->shell_;
                        } else {
                            return dynamic_cast<U *>(promise->shell_);
                        }
                    }
                };

                return Result{this};
            }

        public:
            AsyncActorShell *shell_;
            coroutine_handle<> continuation_;

        private:
            exception_ptr exception_;
        };

        class Detached;

        class ACTOR_API DetachedPromise final {

        public:
            struct InitialAwaiter final {
                [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
                bool await_suspend(coroutine_handle<DetachedPromise> handle) noexcept;
                constexpr void await_resume() const noexcept {}
            };

            struct FinalAwaiter final {
                [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
                bool await_suspend(coroutine_handle<DetachedPromise> handle) noexcept;
                constexpr void await_resume() const noexcept {}
            };

            DetachedPromise() = delete;

            template<class T = void>
            DetachedPromise(AsyncActorShell *shell, Awaitable<T> &)
                : shell_(shell) {
            }

            Detached get_return_object() noexcept;

            constexpr InitialAwaiter initial_suspend() noexcept { return {}; }
            constexpr FinalAwaiter final_suspend() noexcept { return {}; }

            constexpr void return_void() noexcept {}
            void unhandled_exception() noexcept;
            void result();

            template<class U>
            constexpr Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
                return awaitable;
            }

            template<class U>
            constexpr Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
                return std::move(awaitable);
            }

        public:
            AsyncActorShell *shell_;
            coroutine_handle<> continuation_;

        private:
            exception_ptr exception_;
        };

        class ACTOR_API Detached final {

        public:
            using promise_type = DetachedPromise;

            Detached() = delete;

            explicit constexpr Detached(coroutine_handle<promise_type> coro) noexcept
                : coro_(coro) {
            }

        private:
            coroutine_handle<promise_type> coro_;
        };
    }

    template<class T = void>
    class Awaitable final {

        friend class AsyncActorShell;

    public:
        using promise_type = detail::Promise<T>;

        struct Awaiter final {
            coroutine_handle<promise_type> handle;

            explicit Awaiter(coroutine_handle<promise_type> coro) noexcept
                : handle(coro) {
            }

            DISABLE_COPY_MOVE(Awaiter)

            ~Awaiter() {
                if (handle) {
                    handle.destroy();
                    handle = nullptr;
                }
            }

            [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }

            template<class PromiseType>
            auto await_suspend(coroutine_handle<PromiseType> h) noexcept {
                handle.promise().continuation_ = h;
                handle.promise().shell_ = h.promise().shell_;
                return handle;
            }

            auto await_resume() {
                if constexpr (std::is_void_v<T>) {
                    handle.promise().result();
                    handle.destroy();
                    handle = nullptr;
                } else {
                    auto res = std::move(handle.promise()).result();
                    handle.destroy();
                    handle = nullptr;
                    return res;
                }
            }
        };

        Awaitable() = delete;

        explicit Awaitable(coroutine_handle<promise_type> coro) noexcept
            : coro_(coro) {
        }

        ~Awaitable() {
            if (coro_) {
                coro_.destroy();
                coro_ = nullptr;
            }
        }

        DISABLE_COPY(Awaitable)

        Awaitable(Awaitable &&rhs) noexcept
            : coro_(std::exchange(rhs.coro_, nullptr)) {
        }

        Awaitable &operator=(Awaitable &&rhs) noexcept {
            if (this != &rhs) {
                if (coro_) {
                    coro_.destroy();
                    coro_ = nullptr;
                }
                coro_ = std::exchange(rhs.coro_, nullptr);
            }
            return *this;
        }

        [[nodiscard]] AsyncActorShell *shell() const {
            return coro_ != nullptr ? coro_.promise().shell_ : nullptr;
        }

        auto operator co_await() noexcept {
            return Awaiter(std::exchange(coro_, nullptr));
        }

    private:
        coroutine_handle<promise_type> coro_;
    };

    template<class... Results>
    class CompletionHandler final {

        static_assert((!std::is_reference_v<Results> && ...));

        using Promise = detail::Promise<detail::CompletionResult<Results...>>;
        using CoroutineHandle = coroutine_handle<Promise>;

    public:
        CompletionHandler() = delete;

        explicit CompletionHandler(Promise &promise);

        DISABLE_COPY(CompletionHandler)

        CompletionHandler(CompletionHandler &&rhs) noexcept;
        CompletionHandler &operator=(CompletionHandler &&rhs) noexcept;

        void dispatch(Results... values);

        void operator()(Results... values);

    private:
        weak_ptr<AsyncActorShell> shell_;
        CoroutineHandle handle_;
    };

    class ACTOR_API AsyncActorShell : public AbstractActorShell {

    public:
        AsyncActorShell(GameWorld *world, const ExecutorID &id);
        ~AsyncActorShell() override;

        DISABLE_COPY_MOVE(AsyncActorShell)

        template<class Operate, class ... Args>
        requires std::derived_from<Operate, AsyncOperate>
        int64_t createAsyncOpearte(Args &&... args);

        AsyncOperate *findAsyncOperate(int64_t id) const;

        void releaseAsyncOperate(int64_t id);
        void discardAsyncOperate(int64_t id);
        void recycleOperateID(int64_t id);

        void spawnCoroutine(Awaitable<> coro);

        template<class Func>
        requires std::invocable<Func &> && std::same_as<std::invoke_result_t<Func &>, Awaitable<>>
        void spawnCoroutine(Func func) {
            auto transform = [](Func callable) static -> Awaitable<> {
                co_await std::invoke(callable);
            };
            this->spawnCoroutine(transform(std::move(func)));
        }

        void emplaceCoroutineHandle(coroutine_handle<> handle);
        void eraseCoroutineHandle(coroutine_handle<> handle);

    protected:
        void dispose() override;

        void handleExecutable(Envelope &&evl) noexcept override;

    private:
        IdentAllocator<int64_t, false> idAlloc_;
        flat_hash_map<int64_t, unique_ptr<AsyncOperate>> operateMap_;
        flat_hash_set<int64_t> discardSet_;

        flat_hash_set<coroutine_handle<>> coros_;
    };

    template<class... Results>
    CompletionHandler<Results...>::CompletionHandler(Promise &promise)
        : shell_(std::dynamic_pointer_cast<AsyncActorShell>(promise.shell_->shared_from_this())),
          handle_(CoroutineHandle::from_promise(promise)) {
    }

    template<class... Results>
    CompletionHandler<Results...>::CompletionHandler(CompletionHandler &&rhs) noexcept
        : shell_(std::move(rhs.shell_)),
          handle_(std::exchange(rhs.handle_, nullptr)) {
    }

    template<class... Results>
    CompletionHandler<Results...> &CompletionHandler<Results...>::operator=(CompletionHandler &&rhs) noexcept {
        if (this != &rhs) {
            shell_ = std::move(rhs.shell_);
            handle_ = std::exchange(rhs.handle_, nullptr);
        }
        return *this;
    }

    template<class... Results>
    void CompletionHandler<Results...>::dispatch(Results... values) {
        const auto leaf = std::exchange(handle_, nullptr);
        if (!leaf)
            return;

        const auto shell = shell_.lock();
        if (shell == nullptr)
            return;

        if (shell->inLoopThread()) {
            // if (shell->isTerminated())
            //     return;

            auto &promise = leaf.promise();
            const auto parent = promise.continuation_;
            try {
                if constexpr (sizeof...(Results) == 1) {
                    promise.return_value(std::move(values)...);
                } else {
                    promise.return_value(std::tuple<Results...>{std::move(values)...});
                }
            } catch (...) {
                promise.unhandled_exception();
            }
            parent.resume();
            return;
        }

        shell->runInThread([leaf, ...values = std::move(values)]() mutable {
            // if (shell->isTerminated())
            //     return;

            auto &promise = leaf.promise();
            const auto parent = promise.continuation_;
            try {
                if constexpr (sizeof...(Results) == 1) {
                    promise.return_value(std::move(values)...);
                } else {
                    promise.return_value(std::tuple<Results...>{std::move(values)...});
                }
            } catch (...) {
                promise.unhandled_exception();
            }
            parent.resume();
        });
    }

    template<class ... Results>
    void CompletionHandler<Results...>::operator()(Results... values) {
        this->dispatch(std::forward<Results>(values)...);
    }

    template<class Operate, class... Args>
    requires std::derived_from<Operate, AsyncOperate>
    int64_t AsyncActorShell::createAsyncOpearte(Args &&...args) {
        if (isTerminated())
            return -1;

        auto op = make_unique<Operate>(std::forward<Args>(args)...);

        const auto id = idAlloc_.acquireID();
        const auto [_, res] = operateMap_.try_emplace(id, std::move(op));

        return res ? id : -1;
    }

    namespace detail {
        template<class T>
        Promise<T>::Promise()
            : shell_(nullptr) {
        }

        template<class T>
        Awaitable<T> Promise<T>::get_return_object() {
            return Awaitable<T>{coroutine_handle<Promise>::from_promise(*this)};
        }

        template<class T>
        constexpr auto Promise<T>::final_suspend() noexcept {
            struct Result final {
                [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
                auto await_suspend(coroutine_handle<Promise> h) noexcept {
                    return h.promise().continuation_;
                }
                constexpr void await_resume() noexcept {}
            };

            return Result{};
        }
    }

    template<class... Results, class Initiate, class... Args>
    requires std::invocable<Initiate, CompletionHandler<Results...>, Args...>
    Awaitable<detail::CompletionResult<Results...>> asyncInitiate(Initiate init, Args... args) {
        co_await [&](auto *promise) {
            std::invoke(std::move(init), CompletionHandler<Results...>{*promise}, std::move(args)...);
        };

        std::unreachable();

#if defined(_MSC_VER) && !defined(__clang__)
        co_return []() -> detail::CompletionResult<Results...> {
            std::terminate();
        }();
#endif
    };
}
