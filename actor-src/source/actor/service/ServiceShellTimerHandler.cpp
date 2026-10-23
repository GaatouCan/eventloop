#include "actor/service/ServiceShellTimerHandler.h"

#include "DataAsset.h"

#include "actor/service/ServiceShellHandlerContext.h"
#include "actor/service/ServiceShell.h"

namespace uranus::actor {
    int ServiceShellTimerHandler::GetInboundMask() const {
        return static_cast<int>(ServiceShellHandlerMask::kReceived);
    }

    int ServiceShellTimerHandler::GetOutboundMask() const {
        return static_cast<int>(ServiceShellHandlerMask::kCreateTimer) |
               static_cast<int>(ServiceShellHandlerMask::kCancelTimer);
    }

    void ServiceShellTimerHandler::OnServiceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) {
    }

    void ServiceShellTimerHandler::OnShellActive(ServiceShellHandlerContext *ctx) {
    }

    void ServiceShellTimerHandler::OnShellInactive(ServiceShellHandlerContext *ctx) {
    }

    void ServiceShellTimerHandler::OnHandleEnvelope(ServiceShellHandlerContext *ctx, Envelope &&evl) {
        if (evl.type != EnvelopeType::kTimer) {
            ctx->FireEnvelope(std::move(evl));
            return;
        }

        auto *shell = ctx->GetServiceShell();
        if (shell == nullptr)
            return;

        const auto tp = steady_clock::time_point(std::chrono::milliseconds(evl.extend));
        const auto id = static_cast<int32_t>(evl.source);

        this->DispatchTimer(shell, shell->GetService(), id, tp);
    }

    void ServiceShellTimerHandler::OnExceptionCaught(ServiceShellHandlerContext *ctx, const exception &e) {
    }

    void ServiceShellTimerHandler::SendPackage(ServiceShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) {
    }

    int32_t ServiceShellTimerHandler::CreateTimer(
        ServiceShellHandlerContext *ctx,
        ServiceTimerCallback &&cb,
        const int64_t tick,
        const int32_t rate
    ) {
        auto *shell = ctx->GetServiceShell();
        if (shell == nullptr)
            return -1;

        return CallbackTimerHandler::CreateTimer(shell, std::move(cb), tick, rate);
    }

    void ServiceShellTimerHandler::CancelTimer(ServiceShellHandlerContext *ctx, const int32_t tid) {
        CallbackTimerHandler::CancelTimer(tid);
    }
}
