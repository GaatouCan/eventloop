#include "actor/ActorCommonInboundHandler.h"
#include "actor/AbstractActorShell.h"
#include "actor/ActorShellHandlerContext.h"
#include "actor/BaseActor.h"

namespace uranus::actor {
    void ActorCommonInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *shell = ctx->shell();
        auto *actor = shell->getActor();
        auto *pipeline = shell->pipeline();

        switch (evl.type) {
            case EnvelopeType::kRunnable: {
                if (auto *runnable = std::get_if<Runnable>(&evl.payload)) {
                    try {
                        std::invoke(std::move(*runnable));
                    } catch (const std::exception &e) {
                        pipeline->fireException(e);
                    }
                }
            }
            break;
            case EnvelopeType::kRepeate: {
                if (const uint32_t *tick = std::get_if<uint32_t>(&evl.payload)) {
                    actor->onTick(*tick);
                }
            }
            break;
            case EnvelopeType::kTask: {
                if (auto *task = std::get_if<ActorTask>(&evl.payload)) {
                    std::invoke(std::move(*task), actor);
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
