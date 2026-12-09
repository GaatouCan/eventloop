#pragma once

#include "actor/actor.export.h"

#include <common/noncopy.h>


namespace uranus::actor {

    class GameWorld;

    class ACTOR_API ServerModule {

    public:
        ServerModule() = delete;

        explicit ServerModule(GameWorld *world);
        virtual ~ServerModule();

        DISABLE_COPY_MOVE(ServerModule)

        virtual const char *name() const = 0;

        virtual void onStart() = 0;
        virtual void onTerminate() = 0;

        [[nodiscard]] GameWorld *getWorld() const noexcept;

    private:
        GameWorld * const world_;
    };
}

#define GAMEWORLD_MODULE(module) \
    DISABLE_COPY_MOVE(module) \
    [[nodiscard]] constexpr const char *name() const noexcept override { return #module; }
    