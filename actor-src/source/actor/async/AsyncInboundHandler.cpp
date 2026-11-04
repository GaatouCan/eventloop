#include "actor/async/AsyncInboundHandler.h"
#include "actor/ActorShellHandlerContext.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/async/RemoteSession.h"
#include "actor/async/TickTimer.h"

namespace uranus::actor::async {
    void AsyncInboundHandler::OnHandleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *shell = dynamic_cast<AsyncActorShell *>(ctx->GetActorShell());
        if (shell == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kResponse: {
                auto *obj = shell->TakeAsyncObject(evl.extend);
                if (obj == nullptr) {
                    shell->RecycleObjectID(evl.extend);
                    return;
                }

                auto *sess = dynamic_cast<detail::BaseRemoteSession *>(obj);
                if (sess == nullptr)
                    return;

                if (auto *res = std::get_if<PackageUnique>(&evl.payload)) {
                    sess->Dispatch(std::move(*res));
                }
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
                    timer->Dispatch(static_cast<uint32_t>(evl.source), error_code{});
                }
                else if (auto *sess = dynamic_cast<detail::BaseRemoteSession *>(obj)) {
                    // TODO: Timer out error code
                    sess->Dispatch(nullptr, error_code{});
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
