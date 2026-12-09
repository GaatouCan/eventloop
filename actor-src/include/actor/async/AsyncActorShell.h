#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/async/AsyncOperate.h"
#include "actor/async/Awaitable.h"

#include <concepts>
#include <coroutine>
#include <cstdint>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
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

        void spawnCoroutine(Awaitable<void> coro);

        template<class Func>
        requires std::invocable<Func &> && std::same_as<std::invoke_result_t<Func &>, Awaitable<void>>
        void spawnCoroutine(Func func);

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

    template<class Func>
    requires std::invocable<Func &> && std::same_as<std::invoke_result_t<Func &>, Awaitable<void>>
    void AsyncActorShell::spawnCoroutine(Func func) {
        if (!this->inLoopThread()) {
            this->runInThread([this, func = std::move(func)]() mutable {
                this->spawnCoroutine(std::move(func));
            });
            return;
        }

        if (this->isTerminated())
            return;

        auto transform = [](Func callable) static -> Awaitable<> {
            co_await std::invoke(callable);
        };

        this->spawnCoroutine(transform(std::move(func)));
    }
}

#include "actor/async/internal/Awaitable.inl"
