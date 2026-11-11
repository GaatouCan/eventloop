#pragma once

#include "actor/ActorShellInboundHandler.h"
#include "actor/player/PlayerShellHandler.h"


namespace uranus::actor {
    class DataAsset;
}

namespace uranus::actor::player {

    using std::shared_ptr;

    class PlayerShellHandlerContext;
    class PlayerChannel;

    class ACTOR_API PlayerShellInboundHandler : public virtual PlayerShellHandler, public virtual ActorShellInboundHandler {

    public:
        PlayerShellInboundHandler();
        ~PlayerShellInboundHandler() override;

        [[nodiscard]] int getOutboundMask() const override { return 0; }

        virtual void playerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch, DataAsset *data) = 0;
        virtual void channelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) = 0;
    };
}
