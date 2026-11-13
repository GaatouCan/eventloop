#include "actor/async/AsyncInboundHandler.h"
#include "actor/ActorShellHandlerContext.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    void AsyncInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *shell = dynamic_cast<AsyncActorShell *>(ctx->shell());
        if (shell == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kTimeout: {
                // TODO:
            }
            break;
            case EnvelopeType::kResponse: {
                // TODO:
            }
            break;
            default: {
                ctx->fireEnvelope(std::move(evl));
            }
            break;
        }
    }
}
