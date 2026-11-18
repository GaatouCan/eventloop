#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/async/AsyncOperate.h"

#include <coroutine>
#include <exception>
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

        template<class T>
        class Promise final {

        public:
            Promise();

            DISABLE_COPY_MOVE(Promise)

            Awaitable<T> get_return_object();

            suspend_always initial_suspend() noexcept { return {}; }
            auto final_suspend() noexcept;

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
            Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
                return awaitable;
            }

            template<class U>
            Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
                return std::move(awaitable);
            }

        public:
            AsyncActorShell *shell_;
            bool root_;

            coroutine_handle<> continuation_;
            variant<std::monostate, T, exception_ptr> value_;
        };

        template<>
        class ACTOR_API Promise<void> final {

        public:
            struct FinalAwaiter final {
                bool ready = false;

                [[nodiscard]] constexpr bool await_ready() const noexcept { return ready; }
                coroutine_handle<> await_suspend(coroutine_handle<Promise> h) noexcept;
                void await_resume() noexcept;
            };

            Promise();

            DISABLE_COPY_MOVE(Promise)

            Awaitable<void> get_return_object();

            suspend_always initial_suspend() noexcept;
            FinalAwaiter final_suspend() noexcept;

            void unhandled_exception() noexcept;
            void return_void() noexcept;
            void result();

        public:
            AsyncActorShell *shell_;
            bool root_;

            coroutine_handle<> continuation_;
            exception_ptr exception_;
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
                    auto res = std::move(handle.promise().result());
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
            : shell_(nullptr),
              root_(false) {
        }

        template<class T>
        Awaitable<T> Promise<T>::get_return_object() {
            return Awaitable<T>{coroutine_handle<Promise>::from_promise(*this)};
        }

        template<class T>
        auto Promise<T>::final_suspend() noexcept {
            if (root_) {
                shell_->eraseCoroutineHandle(coroutine_handle<Promise>::from_promise(*this));
            }

            struct Result final {
                bool ready = false;
                [[nodiscard]] bool await_ready() const noexcept { return ready; }
                auto await_suspend(coroutine_handle<Promise> h) noexcept {
                    return h.promise().continuation_;
                }
                void await_resume() noexcept {}
            };

            return Result{root_};
        }
    }
}
