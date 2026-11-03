#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/coro/AsioExecutorAdapter.h"


#include <absl/container/flat_hash_map.h>
#include <absl/container/flat_hash_set.h>
#include <common/IdentAllocator.h>

namespace uranus::actor::coro {

    using absl::flat_hash_map;
    using absl::flat_hash_set;

    class ACTOR_API CoroutineActorShell : public AbstractActorShell {

    public:
        CoroutineActorShell(GameWorld *world, const ExecutorID &id);
        ~CoroutineActorShell() override;

        AsioExecutorAdapter get_executor();

    protected:
        void HandleExecutable(Envelope &&evl) override;
        void Dispose() override;

    private:
        IdentAllocator<int64_t, false> id_alloc_;
    };
}

#include "actor/coro/internal/AsioExecutorAdapter.inl"
