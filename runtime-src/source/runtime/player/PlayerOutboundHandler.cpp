#include "runtime/player/PlayerOutboundHandler.h"
#include "runtime/player/PlayerErrorCode.h"
#include "runtime/service/ServiceManager.h"

#include <actor/GameWorld.h>
#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShell.h>
#include <actor/player/PlayerShellHandlerContext.h>


namespace uranus::runtime {

    using std::error_code;

    using actor::player::PlayerShellHandlerMask;
    using actor::player::PlayerShellHandlerContext;
    using actor::player::kInvalidPlayerID;
    using actor::player::PlayerShell;
    using actor::EnvelopeFlag;
    using actor::Envelope;

    int PlayerOutboundHandler::getOutboundMask() const {
        return static_cast<int>(PlayerShellHandlerMask::kSendPackage) |
               static_cast<int>(PlayerShellHandlerMask::kSendRequest) |
               static_cast<int>(PlayerShellHandlerMask::kSendResponse);
    }

    void PlayerOutboundHandler::sendPackage(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<PlayerShell *>(ctx->shell());
        if (shell == nullptr)
            return;

        const auto pid = shell->getPlayerID();
        if (pid == kInvalidPlayerID)
            return;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            const auto *ser_mgr = GET_MODULE(shell, ServiceManager);
            if (const auto ser = ser_mgr->findService(target)) {
                auto evl = Envelope::fromPackage((static_cast<int>(EnvelopeFlag::kFromPlayer) | flag), pid, std::move(pkg));
                ser->pushEnvelope(std::move(evl));
            }
        } else if ((flag & static_cast<int>(EnvelopeFlag::kToClient)) != 0) {
            if (const auto ch = shell->getBoundChannel()) {
                ch->write(std::move(pkg));
            }
        } else {
            ctx->sendPackage(flag, target, std::move(pkg));
        }
    }

    error_code PlayerOutboundHandler::sendRequest(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<PlayerShell *>(ctx->shell());
        if (shell == nullptr)
            return PlayerErrorCode::kPlayerShellNotFound;

        const auto pid = shell->getPlayerID();
        if (pid == kInvalidPlayerID)
            return PlayerErrorCode::kInvaildPlayerID;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            const auto *mgr = GET_MODULE(shell, ServiceManager);
            if (const auto ser = mgr->findService(target)) {
                auto evl = Envelope::fromRequest(static_cast<int>(EnvelopeFlag::kFromPlayer) | flag, pid, sess, std::move(pkg));
                ser->pushEnvelope(std::move(evl));
                return {};
            }
            return PlayerErrorCode::kRemoteTargetNotFound;
        }

        return PlayerErrorCode::kNotSupportedTarget;
    }

    void PlayerOutboundHandler::sendResponse(
        ActorShellHandlerContext *ctx,
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        const auto *shell = dynamic_cast<PlayerShell *>(ctx->shell());
        if (shell == nullptr)
            return;

        const auto pid = shell->getPlayerID();
        if (pid == kInvalidPlayerID)
            return;

        if ((flag & static_cast<int>(EnvelopeFlag::kToService)) != 0) {
            if (const auto *mgr = GET_MODULE(shell, ServiceManager)) {
                if (const auto ser = mgr->findService(target)) {
                    auto evl = Envelope::fromResponse((flag | static_cast<int>(EnvelopeFlag::kFromService)), pid, sess, std::move(pkg));
                    ser->pushEnvelope(std::move(evl));
                }
            }
        }
    }
}
