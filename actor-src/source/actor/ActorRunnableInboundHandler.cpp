#include "actor/ActorRunnableInboundHandler.h"
#include "actor/ActorShellHandlerContext.h"

namespace uranus::actor {
    void ActorRunnableInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        if (evl.type == EnvelopeType::kRunnable) {
            if (auto *runnable = std::get_if<Runnable>(&evl.payload)) {
                std::invoke(std::move(*runnable));
            }
        } else {
            ctx->fireEnvelope(std::move(evl));
        }
    }

    void ActorRunnableInboundHandler::handleDispose(ActorShellHandlerContext *ctx, Envelope &&evl) {
        if (evl.type == EnvelopeType::kRunnable) {
            if (auto *runnable = std::get_if<Runnable>(&evl.payload)) {
                std::invoke(std::move(*runnable));
            }
        } else {
            ctx->fireDispose(std::move(evl));
        }
    }
}
