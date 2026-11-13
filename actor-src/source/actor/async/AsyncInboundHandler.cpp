#include "actor/async/AsyncInboundHandler.h"
#include "actor/ActorShellHandlerContext.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/async/TickTimer.h"

namespace uranus::actor::async {
    void AsyncInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *shell = dynamic_cast<AsyncActorShell *>(ctx->shell());
        if (shell == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kTimeout: {
                const auto tid = evl.source;
                if (auto *temp = shell->findAsyncOperate(tid); temp != nullptr) {
                    if (auto *op = dynamic_cast<detail::BaseAsyncWaitOperate *>(temp)) {
                        std::invoke(*op, (uint32_t)evl.extend, std::error_code{});
                        shell->releaseAsyncOperate(tid);
                    }
                    // TODO: else if other async operate
                }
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
