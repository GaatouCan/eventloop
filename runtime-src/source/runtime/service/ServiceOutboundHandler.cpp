#include "runtime/service/ServiceOutboundHandler.h"
#include "runtime/gateway/Gateway.h"
#include "runtime/player/PlayerManager.h"
#include "runtime/service/ServiceManager.h"

#include <actor/GameWorld.h>
#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShell.h>
#include <actor/service/ServiceShell.h>
#include <actor/service/ServiceShellHandlerContext.h>


namespace uranus::runtime {

    using actor::ServiceShellHandlerMask;
    using actor::Envelope;
    using actor::EnvelopeFlag;
    using actor::kInvalidServiceID;

    int ServiceOutboundHandler::GetOutboundMask() const {
        return static_cast<int>(ServiceShellHandlerMask::kSendPackage) |
               static_cast<int>(ServiceShellHandlerMask::kSendRequest) |
               static_cast<int>(ServiceShellHandlerMask::kSendResponse);
    }

    void ServiceOutboundHandler::SendPackage(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<ServiceShellHandlerContext *>(ctx)->GetServiceShell();
        if (shell == nullptr)
            return;

        const auto sid = shell->GetServiceID();
        if (sid == kInvalidServiceID)
            return;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            if (target == static_cast<int64_t>(sid))
                return;

            const auto *ser_mgr = GET_MODULE(shell, ServiceManager);
            if (const auto dest = ser_mgr->Find(target)) {
                auto evl = Envelope::FromPackage((flag | static_cast<int>(EnvelopeFlag::kFromService)), sid, std::move(pkg));
                dest->PushEnvelope(std::move(evl));
            }
        } else if ((flag & static_cast<int>(EnvelopeFlag::kToPlayer)) != 0) {
            const auto *plr_mgr = GET_MODULE(shell, PlayerManager);
            if (const auto plr = plr_mgr->Find(target)) {
                auto evl = Envelope::FromPackage((flag | static_cast<int>(EnvelopeFlag::kFromService)), sid, std::move(pkg));
                plr->PushEnvelope(std::move(evl));
            }
        } else if ((flag & static_cast<int>(EnvelopeFlag::kToClient)) != 0) {
            const auto *gateway = GET_MODULE(shell, Gateway);
            if (const auto ch = gateway->FindChannel(target)) {
                ch->Write(std::move(pkg));
            }
        } else {
            ctx->SendPackage(flag, target, std::move(pkg));
        }
    }

    void ServiceOutboundHandler::SendRequest(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<ServiceShellHandlerContext *>(ctx)->GetServiceShell();
        if (shell == nullptr)
            return;

        const auto sid = shell->GetServiceID();
        if (sid == kInvalidServiceID)
            return;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            if (target == (int64_t) sid)
                return;

            if (const auto *mgr = GET_MODULE(shell, ServiceManager)) {
                if (const auto dest = mgr->Find(target)) {
                    auto evl = Envelope::FromRequest((static_cast<int>(EnvelopeFlag::kFromService) | flag), sid, sess, shell->GetCurrentTick(), std::move(pkg));
                    dest->PushEnvelope(std::move(evl));
                }
            }
        } else if ((flag & static_cast<int>(EnvelopeFlag::kToPlayer)) != 0) {
            if (const auto *mgr = GET_MODULE(shell, PlayerManager)) {
                if (const auto plr = mgr->Find(target)) {
                    auto evl = Envelope::FromRequest((static_cast<int>(EnvelopeFlag::kFromService) | flag), sid, sess, shell->GetCurrentTick(), std::move(pkg));
                    plr->PushEnvelope(std::move(evl));
                }
            }
        }
    }

    void ServiceOutboundHandler::SendResponse(
        ActorShellHandlerContext *ctx,
        int flag,
        int64_t target,
        int64_t sess,
        uint32_t tick,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<ServiceShellHandlerContext *>(ctx)->GetServiceShell();
        if (shell == nullptr)
            return;

        const auto sid = shell->GetServiceID();
        if (sid == kInvalidServiceID)
            return;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            if (target == (int64_t) sid)
                return;
            if (const auto *mgr = GET_MODULE(shell, ServiceManager)) {
                if (const auto dest = mgr->Find(target)) {
                    auto evl = Envelope::FromResponse((static_cast<int>(EnvelopeFlag::kFromService) | flag), sid, sess, tick, std::move(pkg));
                    dest->PushEnvelope(std::move(evl));
                }
            }
        }

        if ((flag & static_cast<int>(EnvelopeFlag::kToPlayer)) != 0) {
            if (const auto *mgr = GET_MODULE(shell, PlayerManager)) {
                if (const auto plr = mgr->Find(target)) {
                    auto evl = Envelope::FromResponse((static_cast<int>(EnvelopeFlag::kFromService) | flag), sid, sess, tick, std::move(pkg));
                    plr->PushEnvelope(std::move(evl));
                }
            }
        }
    }
}
