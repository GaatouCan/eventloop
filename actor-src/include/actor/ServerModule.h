#pragma once

#include "actor.export.h"

#include <common/noncopy.h>

namespace uranus::actor {

    class GameWorld;

    class ACTOR_API ServerModule {

    public:
        ServerModule() = delete;

        explicit ServerModule(GameWorld *world);
        virtual ~ServerModule();

        DISABLE_COPY_MOVE(ServerModule)

        [[nodiscard]] GameWorld *GetWorld() const { return world_; }

    private:
        GameWorld * const world_;
    };
}
