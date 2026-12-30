#include "actor/ActorShellInboundAdapter.h"

namespace uranus::actor {

    using std::error_code;
    using std::exception_ptr;

    int ActorShellInboundAdapter::getInboundMask() const {
        return static_cast<int>(ActorShellHandlerMask::kReceived);
    }

    void ActorShellInboundAdapter::actorShellActive(ActorShellHandlerContext *ctx) {
    }

    void ActorShellInboundAdapter::actorShellInactive(ActorShellHandlerContext *ctx) {
    }

    void ActorShellInboundAdapter::handleErrorCode(ActorShellHandlerContext *ctx, error_code ec) {
    }

    void ActorShellInboundAdapter::caughtException(ActorShellHandlerContext *ctx, exception_ptr ex) noexcept {
    }

    void ActorShellInboundAdapter::handleBeginProcess(ActorShellHandlerContext *ctx) {
    }

    void ActorShellInboundAdapter::handleAfterProcess(ActorShellHandlerContext *ctx) {
    }

    void ActorShellInboundAdapter::handleDispose(ActorShellHandlerContext *ctx, Envelope &&evl) {
    }
}
