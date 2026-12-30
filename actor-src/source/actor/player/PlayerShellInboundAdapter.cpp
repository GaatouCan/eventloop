#include "actor/player/PlayerShellInboundAdapter.h"

namespace uranus::actor::player {
    int PlayerShellInboundAdapter::getInboundMask() const {
        return static_cast<int>(PlayerShellHandlerMask::kReceived);
    }

    void PlayerShellInboundAdapter::playerInitial(
        PlayerShellHandlerContext *ctx,
        const shared_ptr<PlayerChannel> &ch,
        DataAsset *data
    ) {

    }

    void PlayerShellInboundAdapter::actorShellActive(ActorShellHandlerContext *ctx) {
    }

    void PlayerShellInboundAdapter::channelRebind(
        PlayerShellHandlerContext *ctx,
        const shared_ptr<PlayerChannel> &ch
    ) {

    }

    void PlayerShellInboundAdapter::actorShellInactive(ActorShellHandlerContext *ctx) {
    }

    void PlayerShellInboundAdapter::handleDispose(
        ActorShellHandlerContext *ctx,
        Envelope &&evl
    ) {

    }

    void PlayerShellInboundAdapter::handleBeginProcess(ActorShellHandlerContext *ctx) {
    }

    void PlayerShellInboundAdapter::handleAfterProcess(ActorShellHandlerContext *ctx) {
    }

    void PlayerShellInboundAdapter::handleErrorCode(
        ActorShellHandlerContext *ctx,
        error_code ec
    ) {

    }

    void PlayerShellInboundAdapter::caughtException(
        ActorShellHandlerContext *ctx,
        exception_ptr ex
    ) noexcept {

    }
}
