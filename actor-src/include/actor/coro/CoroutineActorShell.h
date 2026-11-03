#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/coro/AsioExecutorAdapter.h"
#include "actor/coro/AsyncObject.h"
#include "actor/coro/AsioExecutionContext.h"

#include <absl/container/flat_hash_map.h>
#include <common/IdentAllocator.h>

namespace uranus::actor::coro {

    using absl::flat_hash_map;

    class ACTOR_API CoroutineActorShell : public AbstractActorShell {

    public:
        CoroutineActorShell(GameWorld *world, const ExecutorID &id);
        ~CoroutineActorShell() override;

        AsioExecutionContext &GetAsioExecutionContext();
        AsioExecutorAdapter get_executor();

    protected:
        void HandleExecutable(Envelope &&evl) override;
        void Dispose() override;

    private:
        AsioExecutionContext exec_ctx_;

        IdentAllocator<int64_t, false> id_alloc_;
        flat_hash_map<int64_t, AsyncObject *> obj_map_;
    };
}

#include "actor/coro/internal/AsioExecutorAdapter.inl"
