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

        [[nodiscard]] virtual const char *GetModuleName() const noexcept = 0;

        [[nodiscard]] GameWorld *GetWorld() const { return world_; }

        virtual void Initial() = 0;
        virtual void Start() = 0;
        virtual void Stop() = 0;

    private:
        GameWorld * const world_;
    };
}
