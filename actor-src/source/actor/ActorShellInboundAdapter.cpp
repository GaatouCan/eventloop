#include "actor/ActorShellInboundAdapter.h"

namespace uranus::actor {
    int ActorShellInboundAdapter::getInboundMask() const {
        return static_cast<int>(ActorShellHandlerMask::kReceived);
    }

    void ActorShellInboundAdapter::actorShellActive(ActorShellHandlerContext *ctx) {
    }

    void ActorShellInboundAdapter::actorShellInactive(ActorShellHandlerContext *ctx) {
    }

    void ActorShellInboundAdapter::handleErrorCode(ActorShellHandlerContext *ctx, std::error_code ec) {
    }

    void ActorShellInboundAdapter::caughtException(ActorShellHandlerContext *ctx, const exception &e) {
    }
}
