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
                auto *op = shell->FindOpearte(evl.extend);
                if (op == nullptr)
                    return;

                auto *sess = dynamic_cast<detail::BaseRemoteSessionOperate *>(op);
                if (sess == nullptr)
                    return;

                if (evl.tick < 0)
                    return;

                const auto cur = shell->GetCurrentTick();
                if (cur - static_cast<uint32_t>(evl.tick) >= detail::kRemoteSessionTimeoutTick)
                    return;

                if (auto *pkg = std::get_if<PackageUnique>(&evl.payload)) {
                    sess->Dispatch(std::move(*pkg), std::error_code{});
                }
            }
            break;
            case EnvelopeType::kRunnable: {
                if (auto *func = std::get_if<Runnable>(&evl.payload)) {
                    std::invoke(std::move(*func));
                }
            }
            break;
            case EnvelopeType::kTimeout: {
                if (auto *op = shell->FindOpearte(evl.extend)) {
                    if (auto *timeout = dynamic_cast<detail::BaseTickTimerOperate *>(op)) {
                        timeout->Dispatch(static_cast<uint32_t>(evl.tick), std::error_code{});
                        shell->ReleaseOpearte(evl.extend);
                    } else if (auto *sess = dynamic_cast<detail::BaseRemoteSessionOperate *>(op)) {
                        sess->Dispatch(nullptr, AsyncActorShell::ErrorCode::kTimeout);
                        shell->ReleaseOpearte(evl.extend);
                    }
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
