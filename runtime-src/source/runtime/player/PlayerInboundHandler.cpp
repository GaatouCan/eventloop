#include "runtime/player/PlayerInboundHandler.h"
#include "runtime/player/PlayerManager.h"

#include <actor/GameWorld.h>
#include <actor/player/PlayerShell.h>
#include <actor/player/PlayerShellHandlerContext.h>

#include <spdlog/spdlog.h>


namespace uranus::runtime {

    using actor::PlayerShell;
    using actor::BasePlayer;
    using actor::TimePoint;
    using actor::kInvalidPlayerID;
    using actor::PlayerShellHandlerMask;
    using actor::EnvelopeType;
    using actor::EnvelopeFlag;

    PlayerInboundHandler::PlayerInboundHandler()
        : timer_id_(-1) {
    }

    PlayerInboundHandler::~PlayerInboundHandler() = default;

    int PlayerInboundHandler::GetInboundMask() const {
        return static_cast<int>(PlayerShellHandlerMask::kInitial) |
               static_cast<int>(PlayerShellHandlerMask::kActive) |
               static_cast<int>(PlayerShellHandlerMask::kInactive) |
               static_cast<int>(PlayerShellHandlerMask::kRebind) |
               static_cast<int>(PlayerShellHandlerMask::kReceived) |
               static_cast<int>(PlayerShellHandlerMask::kException);
    }

    void PlayerInboundHandler::OnPlayerInitial(
        PlayerShellHandlerContext *ctx,
        const shared_ptr<PlayerChannel> &ch,
        DataAsset *data
    ) {
        if (auto *plr = ctx->GetPlayer(); plr != nullptr) {
            plr->OnInitial(data);
        }
    }

    void PlayerInboundHandler::OnShellActive(PlayerShellHandlerContext *ctx) {
        if (auto *plr = ctx->GetPlayer(); plr != nullptr) {
            plr->OnStart();
        }
    }

    void PlayerInboundHandler::OnShellInactive(PlayerShellHandlerContext *ctx) {
        if (auto *plr = ctx->GetPlayer(); plr != nullptr) {
            plr->OnTerminate();
        }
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
        auto *plr = ctx->GetPlayer();
        if (plr == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kPackage: {
                plr->OnPackage(evl.flag, evl.source, evl.package.get());
            }
            break;
            case EnvelopeType::kRequest: {
                // TODO
            }
            break;
            case EnvelopeType::kResponse: {
                // TODO
            }
            break;
            default: break;
        }
    }

    void PlayerInboundHandler::OnExceptionCaught(PlayerShellHandlerContext *ctx, const exception &e) {
        const auto *shell = ctx->GetPlayerShell();
        if (const auto pid = shell->GetPlayerID(); pid != kInvalidPlayerID) {
            SPDLOG_CRITICAL("PlayerShell[{}] has caught exception: {}", pid, e.what());
            return;
        }

        SPDLOG_CRITICAL("PlayerShell[{:p}] has caught exception: {}", static_cast<const void *>(shell), e.what());
    }
}
