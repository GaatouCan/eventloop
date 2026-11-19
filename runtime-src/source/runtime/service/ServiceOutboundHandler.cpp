#include "runtime/service/ServiceOutboundHandler.h"
#include "runtime/service/ServiceErrorCode.h"
#include "runtime/gateway/Gateway.h"
#include "runtime/player/PlayerManager.h"
#include "runtime/service/ServiceManager.h"

#include <actor/GameWorld.h>
#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShell.h>
#include <actor/service/ServiceShell.h>
#include <actor/service/ServiceShellHandlerContext.h>


namespace uranus::runtime {

    using std::error_code;

    using actor::service::ServiceShellHandlerMask;
    using actor::Envelope;
    using actor::EnvelopeFlag;
    using actor::service::kInvalidServiceID;

    int ServiceOutboundHandler::getOutboundMask() const {
        return static_cast<int>(ServiceShellHandlerMask::kSendPackage) |
               static_cast<int>(ServiceShellHandlerMask::kSendRequest) |
               static_cast<int>(ServiceShellHandlerMask::kSendResponse);
    }

    void ServiceOutboundHandler::sendPackage(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<ServiceShell *>(ctx->shell());
        if (shell == nullptr)
            return;

        const auto sid = shell->getServiceID();
        if (sid == kInvalidServiceID)
            return;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            if (target == static_cast<int64_t>(sid))
                return;

            const auto *ser_mgr = GET_MODULE(shell, ServiceManager);
            if (const auto dest = ser_mgr->findService(target)) {
                auto evl = Envelope::fromPackage((flag | static_cast<int>(EnvelopeFlag::kFromService)), sid, std::move(pkg));
                dest->pushEnvelope(std::move(evl));
            }
        } else if ((flag & static_cast<int>(EnvelopeFlag::kToPlayer)) != 0) {
            const auto *plr_mgr = GET_MODULE(shell, PlayerManager);
            if (const auto plr = plr_mgr->findPlayer(target)) {
                auto evl = Envelope::fromPackage((flag | static_cast<int>(EnvelopeFlag::kFromService)), sid, std::move(pkg));
                plr->pushEnvelope(std::move(evl));
            }
        } else if ((flag & static_cast<int>(EnvelopeFlag::kToClient)) != 0) {
            const auto *gateway = GET_MODULE(shell, Gateway);
            if (const auto ch = gateway->findChannel(target)) {
                ch->write(std::move(pkg));
            }
        } else {
            ctx->sendPackage(flag, target, std::move(pkg));
        }
    }

    error_code ServiceOutboundHandler::sendRequest(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<ServiceShell *>(ctx->shell());
        if (shell == nullptr)
            return ServiceErrorCode::kServiceShellNotFound;

        const auto sid = shell->getServiceID();
        if (sid == kInvalidServiceID)
            return ServiceErrorCode::kInvaildServiceID;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            if (target == static_cast<int64_t>(sid))
                return ServiceErrorCode::kNotSupportedTarget;

            const auto *mgr = GET_MODULE(shell, ServiceManager);
            if (const auto ser = mgr->findService(target)) {
                auto evl = Envelope::fromRequest(static_cast<int>(EnvelopeFlag::kFromService) | flag, sid, sess, std::move(pkg));
                ser->pushEnvelope(std::move(evl));
                return {};
            }
            return ServiceErrorCode::kRemoteTargetNotFound;
        }

        if ((flag & static_cast<int>(EnvelopeFlag::kToPlayer)) != 0) {
            const auto *mgr = GET_MODULE(shell, PlayerManager);
            if (const auto plr = mgr->findPlayer(target)) {
                auto evl = Envelope::fromRequest(static_cast<int>(EnvelopeFlag::kFromService) | flag, sid, sess, std::move(pkg));
                plr->pushEnvelope(std::move(evl));
                return {};
            }
            return ServiceErrorCode::kRemoteTargetNotFound;
        }

        return ServiceErrorCode::kNotSupportedTarget;
    }

    void ServiceOutboundHandler::sendResponse(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<ServiceShell *>(ctx->shell());
        if (shell == nullptr)
            return;

        const auto sid = shell->getServiceID();
        if (sid == kInvalidServiceID)
            return;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            if (target == static_cast<int64_t>(sid))
                return;

            if (const auto *mgr = GET_MODULE(shell, ServiceManager)) {
                if (const auto dest = mgr->findService(target)) {
                    auto evl = Envelope::fromResponse((static_cast<int>(EnvelopeFlag::kFromService) | flag), sid, sess, std::move(pkg));
                    dest->pushEnvelope(std::move(evl));
                }
            }
        }

        if ((flag & static_cast<int>(EnvelopeFlag::kToPlayer)) != 0) {
            if (const auto *mgr = GET_MODULE(shell, PlayerManager)) {
                if (const auto plr = mgr->findPlayer(target)) {
                    auto evl = Envelope::fromResponse((static_cast<int>(EnvelopeFlag::kFromService) | flag), sid, sess, std::move(pkg));
                    plr->pushEnvelope(std::move(evl));
                }
            }
        }
    }
}
