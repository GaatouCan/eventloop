#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/async/AsyncOperate.h"

#include <absl/container/flat_hash_map.h>
#include <asio/execution_context.hpp>
#include <asio/execution/blocking.hpp>
#include <asio/execution/context.hpp>
#include <common/IdentAllocator.h>


namespace uranus::actor::async {

    using absl::flat_hash_map;
    using common::IdentAllocator;
    using asio::execution_context;
    using asio::execution::blocking_t;
    using asio::execution::context_t;


    class ACTOR_API AsyncActorShell : public AbstractActorShell {

    public:
        class ACTOR_API AsyncContext final : public execution_context {

        public:
            AsyncContext() = delete;

            explicit AsyncContext(AsyncActorShell *shell) noexcept;
            ~AsyncContext();

            [[nodiscard]] AsyncActorShell *shell() const noexcept;

        private:
            AsyncActorShell * const shell_;
        };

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

        class ACTOR_API AsyncDetached final {

        public:
            explicit AsyncDetached(AsyncActorShell *shell) noexcept;

            void operator()(const std::exception_ptr &ex) const noexcept;

        private:
            AsyncActorShell * const shell_;
        };

        AsyncActorShell(GameWorld *world, const ExecutorID &id);
        ~AsyncActorShell() override;

        DISABLE_COPY_MOVE(AsyncActorShell)

        execution_context &get_execution_context();
        ExecutorAdapter get_executor() noexcept;
        AsyncDetached detached() noexcept;

        template<class Operate, class ... Args>
        requires std::derived_from<Operate, AsyncOperate>
        int64_t createAsyncOperate(Args &&... args);

        AsyncOperate *findAsyncOperate(int64_t id) const;

        void releaseAsyncOperate(int64_t id);
        void discardAsyncOperate(int64_t id);
        void recycleOperateID(int64_t id);

    protected:
        void dispose() override;

        void handleExecutable(Envelope &&evl) noexcept override;

    private:
        AsyncContext asyncCtx_;

        IdentAllocator<int64_t, false> idAlloc_;
        flat_hash_map<int64_t, unique_ptr<AsyncOperate>> operates_;
    };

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

    template<class Operate, class ... Args>
    requires std::derived_from<Operate, AsyncOperate>
    int64_t AsyncActorShell::createAsyncOperate(Args &&...args) {
        if (isTerminated())
            return -1;

        auto op = make_unique<Operate>(std::forward<Args>(args)...);

        const auto id = idAlloc_.acquireID();
        const auto [_, res] = operates_.try_emplace(id, std::move(op));

        return res ? id : -1;
    }
}
