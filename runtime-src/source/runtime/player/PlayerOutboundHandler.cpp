#include "runtime/player/PlayerOutboundHandler.h"
#include "runtime/service/ServiceManager.h"

#include <actor/GameWorld.h>
#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShell.h>
#include <actor/player/PlayerShellHandlerContext.h>


namespace uranus::runtime {

    using actor::PlayerShellHandlerMask;
    using actor::PlayerShellHandlerContext;
    using actor::kInvalidPlayerID;
    using actor::EnvelopeFlag;
    using actor::Envelope;

    int PlayerOutboundHandler::GetOutboundMask() const {
        return static_cast<int>(PlayerShellHandlerMask::kSendPackage) |
               static_cast<int>(PlayerShellHandlerMask::kSendRequest) |
               static_cast<int>(PlayerShellHandlerMask::kSendResponse);
    }

    void PlayerOutboundHandler::SendPackage(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<PlayerShellHandlerContext *>(ctx)->GetPlayerShell();
        if (shell == nullptr)
            return;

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

    void PlayerOutboundHandler::SendRequest(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<PlayerShellHandlerContext *>(ctx)->GetPlayerShell();
        if (shell == nullptr)
            return;

        const auto pid = shell->GetPlayerID();
        if (pid == kInvalidPlayerID)
            return;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            const auto *ser_mgr = GET_MODULE(shell, ServiceManager);
            if (const auto ser = ser_mgr->Find(target)) {
                auto evl = Envelope::FromRequest((static_cast<int>(EnvelopeFlag::kFromPlayer) | flag), pid, sess, shell->GetCurrentTick(), std::move(pkg));
                ser->PushEnvelope(std::move(evl));
            }
        }
    }

    void PlayerOutboundHandler::SendResponse(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        const int64_t sess,
        const uint32_t tick,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<PlayerShellHandlerContext *>(ctx)->GetPlayerShell();
        if (shell == nullptr)
            return;

        const auto pid = shell->GetPlayerID();
        if (pid == kInvalidPlayerID)
            return;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            if (const auto *mgr = GET_MODULE(shell, ServiceManager)) {
                if (const auto ser = mgr->Find(target)) {
                    auto evl = Envelope::FromResponse((flag | static_cast<int>(EnvelopeFlag::kFromService)), pid, sess, tick, std::move(pkg));
                    ser->PushEnvelope(std::move(evl));
                }
            }
        }
    }
}
