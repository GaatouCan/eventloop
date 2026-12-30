#include "actor/service/ServiceShellInboundAdapter.h"

namespace uranus::actor::service {
    int ServiceShellInboundAdapter::getInboundMask() const {
        return static_cast<int>(ServiceShellHandlerMask::kReceived);
    }

    void ServiceShellInboundAdapter::serviceInitial(
        ServiceShellHandlerContext *ctx,
        DataAsset *data
    ) {

    }

    void ServiceShellInboundAdapter::actorShellActive(ActorShellHandlerContext *ctx) {
    }

    void ServiceShellInboundAdapter::actorShellInactive(ActorShellHandlerContext *ctx) {
    }

    void ServiceShellInboundAdapter::handleDispose(
        ActorShellHandlerContext *ctx,
        Envelope &&evl
    ) {

    }

    void ServiceShellInboundAdapter::handleBeginProcess(ActorShellHandlerContext *ctx) {
    }

    void ServiceShellInboundAdapter::handleAfterProcess(ActorShellHandlerContext *ctx) {
    }

    void ServiceShellInboundAdapter::handleErrorCode(
        ActorShellHandlerContext *ctx,
        error_code ec
    ) {
    }

    void ServiceShellInboundAdapter::caughtException(
        ActorShellHandlerContext *ctx,
        exception_ptr ex
    ) noexcept {
    }
}
