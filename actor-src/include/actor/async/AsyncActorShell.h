#pragma once

#include "actor/AbstractActorShell.h"
// #include "actor/async/AsyncOperate.h"

// #include <concepts>
// #include <coroutine>
// #include <memory>
// #include <type_traits>
// #include <utility>
// #include <absl/container/flat_hash_map.h>
// #include <absl/container/flat_hash_set.h>
// #include <common/IdentAllocator.h>

#include <absl/container/flat_hash_map.h>
#include <asio/execution_context.hpp>
#include <asio/execution/blocking.hpp>
#include <asio/execution/context.hpp>


namespace uranus::actor::async {

    using absl::flat_hash_map;
    using asio::execution_context;
    using asio::execution::blocking_t;
    using asio::execution::context_t;


    class ACTOR_API AsyncActorShell : public AbstractActorShell, public execution_context {

    public:
        class ACTOR_API ExecutorAdapter {

        public:
            explicit ExecutorAdapter(AsyncActorShell *shell) noexcept;
            ~ExecutorAdapter();

            ExecutorAdapter(const ExecutorAdapter &rhs) noexcept;
            ExecutorAdapter &operator=(const ExecutorAdapter &rhs) noexcept;

            ExecutorAdapter(ExecutorAdapter &&rhs) noexcept;
            ExecutorAdapter &operator=(ExecutorAdapter &&rhs) noexcept;

            bool operator==(const ExecutorAdapter &rhs) const noexcept;

            [[nodiscard]] blocking_t query(blocking_t) const noexcept;
            [[nodiscard]] execution_context &query(context_t) const noexcept;

            [[nodiscard]] ExecutorAdapter require(blocking_t::never_t) const noexcept;
            [[nodiscard]] ExecutorAdapter require(blocking_t::possibly_t) const noexcept;

            template<class Func>
            void execute(Func &&func) const;

            [[nodiscard]] AsyncActorShell *shell() const noexcept;

        private:
            AsyncActorShell *shell_;
            bool enqueue_;
        };

        using AbstractActorShell::shutdown;

        AsyncActorShell(GameWorld *world, const ExecutorID &id);
        ~AsyncActorShell() override;

        DISABLE_COPY_MOVE(AsyncActorShell)

        ExecutorAdapter get_executor() noexcept;

        // template<class Operate, class ... Args>
        // requires std::derived_from<Operate, AsyncOperate>
        // int64_t createAsyncOpearte(Args &&... args);
        //
        // AsyncOperate *findAsyncOperate(int64_t id) const;
        //
        // void releaseAsyncOperate(int64_t id);
        // void discardAsyncOperate(int64_t id);
        // void recycleOperateID(int64_t id);

        // void spawnCoroutine(Awaitable<void> coro);
        //
        // template<class Func>
        // requires std::invocable<Func &> && std::same_as<std::invoke_result_t<Func &>, Awaitable<void>>
        // void spawnCoroutine(Func func);
        //
        // void emplaceCoroutineHandle(coroutine_handle<> handle);
        // void eraseCoroutineHandle(coroutine_handle<> handle);

    protected:
        void dispose() override;

        void handleExecutable(Envelope &&evl) noexcept override;

    // private:
    //     IdentAllocator<int64_t, false> idAlloc_;
    //     flat_hash_map<int64_t, unique_ptr<AsyncOperate>> operateMap_;
    //     flat_hash_set<int64_t> discardSet_;

        // flat_hash_set<coroutine_handle<>> coros_;
    };

    // template<class Operate, class... Args>
    // requires std::derived_from<Operate, AsyncOperate>
    // int64_t AsyncActorShell::createAsyncOpearte(Args &&...args) {
    //     if (isTerminated())
    //         return -1;
    //
    //     auto op = make_unique<Operate>(std::forward<Args>(args)...);
    //
    //     const auto id = idAlloc_.acquireID();
    //     const auto [_, res] = operateMap_.try_emplace(id, std::move(op));
    //
    //     return res ? id : -1;
    // }

    // template<class Func>
    // requires std::invocable<Func &> && std::same_as<std::invoke_result_t<Func &>, Awaitable<void>>
    // void AsyncActorShell::spawnCoroutine(Func func) {
    //     if (!this->inLoopThread()) {
    //         this->runInThread([this, func = std::move(func)]() mutable {
    //             this->spawnCoroutine(std::move(func));
    //         });
    //         return;
    //     }
    //
    //     if (this->isTerminated())
    //         return;
    //
    //     auto transform = [](Func callable) static -> Awaitable<> {
    //         co_await std::invoke(callable);
    //     };
    //
    //     this->spawnCoroutine(transform(std::move(func)));
    // }
    template<class Func>
    void AsyncActorShell::ExecutorAdapter::execute(Func &&func) const {
        if (shell_ == nullptr)
            return;

        if (!enqueue_ && shell_->inLoopThread()) {
            std::invoke(func);
            return;
        }

        shell_->runInThread(std::forward<Func>(func));
    }
}

// #include "actor/async/internal/Awaitable.inl"
