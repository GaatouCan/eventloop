#include "runtime/player/PlayerOutboundHandler.h"
#include "runtime/service/ServiceManager.h"

#include <actor/GameWorld.h>
#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShell.h>
#include <actor/player/PlayerShellHandlerContext.h>
#include <actor/service/ServiceShell.h>

namespace uranus::runtime {

    using actor::PlayerShellHandlerMask;
    using actor::kInvalidPlayerID;
    using actor::EnvelopeFlag;
    using actor::Envelope;

    int PlayerOutboundHandler::GetOutboundMask() const {
        return static_cast<int>(PlayerShellHandlerMask::kSendPackage);
    }

    void PlayerOutboundHandler::SendPackage(
        PlayerShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        const auto *shell = ctx->GetPlayerShell();

        const auto pid = shell->GetPlayerID();
        if (pid == kInvalidPlayerID)
            return;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            const auto *ser_mgr = GET_MODULE(shell, ServiceManager);
            if (const auto ser = ser_mgr->Find(target)) {
                auto evl = Envelope::FromPackage((static_cast<int>(EnvelopeFlag::kFromPlayer) | flag), pid, std::move(pkg));
                ser->PushEnvelope(std::move(evl));
            }
        } else if ((flag & static_cast<int>(EnvelopeFlag::kToClient)) != 0) {
            if (const auto ch = shell->GetBoundChannel()) {
                ch->Write(std::move(pkg));
            }
        } else {
            ctx->SendPackage(flag, target, std::move(pkg));
        }
    }

    int32_t PlayerOutboundHandler::CreateTimer(
        PlayerShellHandlerContext *ctx,
        PlayerTimerCallback &&cb,
        int64_t tick,
        int32_t rate
    ) {
        return -1;
    }

    void PlayerOutboundHandler::CancelTimer(PlayerShellHandlerContext *ctx, int32_t tid) {
    }
}
