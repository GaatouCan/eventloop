#include "actor/ActorShellInboundHandler.h"

namespace uranus::actor {
    ActorShellInboundHandler::ActorShellInboundHandler() = default;
    ActorShellInboundHandler::~ActorShellInboundHandler() = default;

    void ActorShellInboundHandler::OnHandleErrorCode(ActorShellHandlerContext *, std::error_code) {
    }
}
