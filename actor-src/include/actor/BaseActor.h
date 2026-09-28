#pragma once

#include "actor.export.h"

#include <common/noncopy.h>

namespace uranus::actor {

    class ActorContext;
    class DataAsset;

    class ACTOR_API BaseActor {

    public:
        BaseActor() = delete;

        explicit BaseActor(ActorContext *ctx);
        virtual ~BaseActor();

        DISABLE_COPY_MOVE(BaseActor)

        [[nodiscard]] ActorContext *GetActorContext() const { return ctx_; }

        virtual void OnInitial();
        virtual void OnStart(const DataAsset *data);
        virtual void OnTerminate();

    private:
        ActorContext * const ctx_;
    };
}
