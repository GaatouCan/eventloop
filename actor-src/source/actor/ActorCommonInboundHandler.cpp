#include "actor/ActorCommonInboundHandler.h"
#include "actor/AbstractActorShell.h"
#include "actor/ActorShellHandlerContext.h"
#include "actor/BaseActor.h"

namespace uranus::actor {
    void ActorCommonInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        switch (evl.type) {
            case EnvelopeType::kRunnable: {
                if (auto *runnable = std::get_if<Runnable>(&evl.payload)) {
                    std::invoke(*runnable);
                }
            }
            break;
            case EnvelopeType::kRepeate: {
                if (const uint32_t *tick = std::get_if<uint32_t>(&evl.payload)) {
                    ctx->shell()->getActor()->onTick(*tick);
                }
            }
            break;
            default: {
                ctx->fireEnvelope(std::move(evl));
                break;
            }
        }
    }
}
