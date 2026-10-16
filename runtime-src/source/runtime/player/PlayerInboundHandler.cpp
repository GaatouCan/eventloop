#include "runtime/player/PlayerInboundHandler.h"

namespace uranus::runtime {
    int PlayerInboundHandler::GetInboundMask() const {
        // TODO
        return 0;
    }

    void PlayerInboundHandler::OnPlayerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) {
    }

    void PlayerInboundHandler::OnShellActive(PlayerShellHandlerContext *ctx) {
    }

    void PlayerInboundHandler::OnShellInactive(PlayerShellHandlerContext *ctx) {
    }

    void PlayerInboundHandler::OnChannelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) {
    }

    void PlayerInboundHandler::OnHandleEnvelope(PlayerShellHandlerContext *ctx, Envelope &&evl) {
    }

    void PlayerInboundHandler::OnExceptionCaught(PlayerShellHandlerContext *ctx, const exception &e) {
    }
}
