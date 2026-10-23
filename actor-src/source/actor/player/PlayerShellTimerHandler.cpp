#include "actor/player/PlayerShellTimerHandler.h"
#include "actor/player/PlayerShell.h"
#include "actor/player/PlayerShellHandlerContext.h"

namespace uranus::actor {
    int PlayerShellTimerHandler::GetInboundMask() const {
        return static_cast<int>(PlayerShellHandlerMask::kReceived);
    }

    int PlayerShellTimerHandler::GetOutboundMask() const {
        return static_cast<int>(PlayerShellHandlerMask::kCreateTimer) |
               static_cast<int>(PlayerShellHandlerMask::kCancelTimer);
    }

    void PlayerShellTimerHandler::OnHandleEnvelope(PlayerShellHandlerContext *ctx, Envelope &&evl) {
        if (evl.type != EnvelopeType::kTimer) {
            ctx->FireEnvelope(std::move(evl));
            return;
        }

        auto *shell = ctx->GetPlayerShell();
        if (shell == nullptr)
            return;

        const auto tp = steady_clock::time_point(std::chrono::milliseconds(evl.extend));
        const auto id = static_cast<int32_t>(evl.source);

        this->DispatchTimer(shell, shell->GetPlayer(), id, tp);
    }

    void PlayerShellTimerHandler::OnPlayerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch, DataAsset *data) {
    }

    void PlayerShellTimerHandler::OnShellActive(PlayerShellHandlerContext *ctx) {
    }

    void PlayerShellTimerHandler::OnShellInactive(PlayerShellHandlerContext *ctx) {
    }

    void PlayerShellTimerHandler::OnChannelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) {
    }

    void PlayerShellTimerHandler::OnExceptionCaught(PlayerShellHandlerContext *ctx, const exception &e) {
    }

    void PlayerShellTimerHandler::SendPackage(PlayerShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) {
    }

    int32_t PlayerShellTimerHandler::CreateTimer(
        PlayerShellHandlerContext *ctx,
        PlayerTimerCallback &&cb,
        const int64_t tick,
        const int32_t rate
    ) {
        auto *shell = ctx->GetPlayerShell();
        if (shell == nullptr)
            return -1;

        return CallbackTimerHandler::CreateTimer(shell, std::move(cb), tick, rate);
    }

    void PlayerShellTimerHandler::CancelTimer(PlayerShellHandlerContext *ctx, const int32_t tid) {
        CallbackTimerHandler::CancelTimer(tid);
    }
}
