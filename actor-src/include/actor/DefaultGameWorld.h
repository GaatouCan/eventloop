#pragma once

#include "GameWorld.h"

#include <eventloop/DefaultEventLoop.h>

namespace uranus::actor {

    using eventloop::DefaultEventLoop;
    using std::shared_ptr;

    class ACTOR_API DefaultGameWorld : public GameWorld, public DefaultEventLoop<Envelope> {

    public:
        DefaultGameWorld();
        ~DefaultGameWorld() override;

        [[nodiscard]] shared_ptr<spdlog::logger> GetLogger() const noexcept override;

        void Run(int num) override;
        void Start(int num) override;

        void ShutdownGracefully() override;

    private:
        shared_ptr<spdlog::logger> logger_;
    };
}
