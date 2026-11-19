#pragma once

#include "actor/GameWorld.h"

#include <eventloop/DefaultEventLoop.h>


namespace uranus::actor {

    using eventloop::DefaultEventLoop;

    class ACTOR_API DefaultGameWorld : public GameWorld, public DefaultEventLoop<Envelope> {

    public:
        DefaultGameWorld();
        ~DefaultGameWorld() override;

        DISABLE_COPY_MOVE(DefaultGameWorld)

        void run(int num) override;
        void shutdownGracefully() override;
    };
}
