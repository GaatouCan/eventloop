#include "actor/async/AsyncInboundHandler.h"
#include "actor/ActorShellHandlerContext.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/async/TickTimer.h"

namespace uranus::actor::async {
    void AsyncInboundHandler::OnHandleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *shell = dynamic_cast<AsyncActorShell *>(ctx->GetActorShell());
        if (shell == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kResponse: {
            }
            break;
            case EnvelopeType::kFunctor: {
                if (auto *func = std::get_if<AnyInvocable<void()>>(&evl.payload)) {
                    std::invoke(std::move(*func));
                }
            }
            break;
            case EnvelopeType::kTimer: {
                auto *obj = shell->TakeAsyncObject(evl.extend);
                if (obj == nullptr)
                    return;

                if (auto *timer = dynamic_cast<detail::BaseTickTimer *>(obj)) {
                    shell->RecycleObjectID(evl.extend);
                    timer->Dispatch(static_cast<uint32_t>(evl.source), std::error_code{});
                }
            }
            break;
            default: {
                ctx->FireEnvelope(std::move(evl));
                break;
            }
        }
    }
}
