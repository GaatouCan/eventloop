#include "runtime/player/PlayerInboundHandler.h"
#include "runtime/player/PlayerManager.h"

#include <actor/GameWorld.h>
#include <actor/player/PlayerShell.h>
#include <actor/player/PlayerShellHandlerContext.h>


namespace uranus::runtime {
    using actor::PlayerShell;
    using actor::BasePlayer;
    using actor::TimePoint;
    using actor::kInvalidPlayerID;
    using actor::PlayerShellHandlerMask;

    PlayerInboundHandler::PlayerInboundHandler()
        : timer_id_(-1) {
    }

    PlayerInboundHandler::~PlayerInboundHandler() = default;

    int PlayerInboundHandler::GetInboundMask() const {
        return static_cast<int>(PlayerShellHandlerMask::kRebind) |
               static_cast<int>(PlayerShellHandlerMask::kReceived) |
               static_cast<int>(PlayerShellHandlerMask::kException);
    }

    void PlayerInboundHandler::OnPlayerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) {
    }

    void PlayerInboundHandler::OnShellActive(PlayerShellHandlerContext *ctx) {
    }

    void PlayerInboundHandler::OnShellInactive(PlayerShellHandlerContext *ctx) {
    }

    void PlayerInboundHandler::OnChannelRebind(
        PlayerShellHandlerContext *ctx,
        const shared_ptr<PlayerChannel> &ch
    ) {
        auto *shell = ctx->GetPlayerShell();

        const auto pid = shell->GetPlayerID();
        if (pid == kInvalidPlayerID)
            return;

        if (ch != nullptr) {
            timer_id_ = -1;
            return;
        }

        auto *plr_mgr = GET_MODULE(ch, PlayerManager);

        if (timer_id_ < 0) {
            timer_id_ = shell->CreateTimer([plr_mgr, pid](BasePlayer *plr, TimePoint tp) {
                plr_mgr->RemovePlayer(pid);
            }, 500, -1);
        }
    }

    void PlayerInboundHandler::OnHandleEnvelope(PlayerShellHandlerContext *ctx, Envelope &&evl) {
    }

    void PlayerInboundHandler::OnExceptionCaught(PlayerShellHandlerContext *ctx, const exception &e) {
    }
}
