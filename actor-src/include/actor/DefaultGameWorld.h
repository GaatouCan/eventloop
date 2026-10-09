#pragma once

#include "GameWorld.h"

#include <eventloop/DefaultEventLoop.h>

namespace uranus::actor {

    using eventloop::DefaultEventLoop;
    using std::shared_ptr;

    inline constexpr auto kDefaultGameWorldLogger = "GameWorld";

    class ACTOR_API DefaultGameWorld : public GameWorld, public DefaultEventLoop<Envelope> {

    public:
        DefaultGameWorld();
        ~DefaultGameWorld() override;

        void Run(int num) override;
        void Start(int num) override;

        void ShutdownGracefully() override;
    };
}
