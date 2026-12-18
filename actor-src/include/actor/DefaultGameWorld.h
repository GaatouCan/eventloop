#pragma once

#include "actor/GameWorld.h"

#include <eventloop/DefaultEventLoop.h>


namespace uranus::actor {

    using eventloop::DefaultEventLoop;

    /***************************************************************************
     * 用 DefaultEventLoop 驱动 Actor 信封的世界基类。
     * 派生类实现模块注册与查找，并在事件循环启停前安排模块生命周期，参见 GameWorldEngine。
     **************************************************************************/
    class ACTOR_API DefaultGameWorld : public GameWorld, public DefaultEventLoop<Envelope> {

    public:
        DefaultGameWorld();
        ~DefaultGameWorld() override;

        DISABLE_COPY_MOVE(DefaultGameWorld)

        void run(int num) override;
        void shutdownGracefully() override;
    };
}
