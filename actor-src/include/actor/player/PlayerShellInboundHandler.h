#pragma once

#include "actor/ActorShellInboundHandler.h"
#include "actor/player/PlayerShellHandler.h"

namespace uranus::actor {

    using std::shared_ptr;

    class PlayerShellHandlerContext;
    class PlayerChannel;
    class DataAsset;

    class ACTOR_API PlayerShellInboundHandler : public virtual PlayerShellHandler, public virtual ActorShellInboundHandler {

    public:
        PlayerShellInboundHandler();
        ~PlayerShellInboundHandler() override;

        [[nodiscard]] int GetOutboundMask() const override { return 0; }

        virtual void OnPlayerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch, DataAsset *data) = 0;
        virtual void OnChannelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) = 0;
    };
}
