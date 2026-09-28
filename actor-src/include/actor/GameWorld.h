#pragma once

#include "Envelope.h"

#include <eventloop/EventLoop.h>


namespace uranus::actor {

    using eventloop::EventLoop;

    class ACTOR_API GameWorld : public EventLoop<Envelope> {

    public:
        GameWorld();
        ~GameWorld() override;

        DISABLE_COPY_MOVE(GameWorld)
    };
}
