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

        const auto tp = steady_clock::time_point(steady_clock::duration(evl.extend));
        const auto id = static_cast<int32_t>(evl.source);

        if (const auto it = timer_map_.find(id); it != timer_map_.end()) {
            auto &timer = it->second;
            auto *plr = ctx->GetPlayer();
            std::invoke(timer.cb, plr, tp);

            if (timer.rate >= 0) {
                shell->Timeout(timer.rate, id);
                return;
            }

            timer_map_.erase(it);
        }

        timer_id_alloc_.RecycleID(id);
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

        const int32_t id = timer_id_alloc_.AcquireID();
        RepeatedTimer timer{
            .id = id,
            .rate = rate,
            .cb = std::move(cb)
        };

        timer_map_.insert_or_assign(id, std::move(timer));
        shell->Timeout(tick, id);

        return id;
    }

    void PlayerShellTimerHandler::CancelTimer(PlayerShellHandlerContext *ctx, const int32_t tid) {
        timer_map_.erase(tid);
    }
}
