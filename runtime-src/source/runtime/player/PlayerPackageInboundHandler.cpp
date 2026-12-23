#include "runtime/player/PlayerPackageInboundHandler.h"
#include "runtime/player/AbstractPlayer.h"

#include <actor/player/PlayerShell.h>
#include <actor/player/PlayerShellHandlerContext.h>


namespace uranus::runtime {

    using actor::EnvelopeType;
    using actor::EnvelopeFlag;
    using actor::player::PlayerShellHandlerContext;

    void PlayerPackageInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *plr = dynamic_cast<PlayerShellHandlerContext *>(ctx)->getPlayer();
        if (plr == nullptr)
            return;

        auto *shell = dynamic_cast<PlayerShellHandlerContext *>(ctx)->getPlayerShell();
        if (shell == nullptr)
            return;

        if (!shell->hasAttr(kPlayerLoadCompleted)) {
            ctx->fireEnvelope(std::move(evl));
            return;
        }

        switch (evl.type) {
            case EnvelopeType::kRepeated: {
                plr->onTick(evl.source);
            }
            break;
            case EnvelopeType::kPackage: {
                if (const auto *pkg = std::get_if<PackageUnique>(&evl.payload)) {
                    plr->onPackage(evl.flag, evl.source, pkg->get());
                }
            }
            break;
            case EnvelopeType::kRequest: {
                if (const auto *pkg = std::get_if<PackageUnique>(&evl.payload)) {
                    static constexpr auto kFlag = static_cast<int>(EnvelopeFlag::kToService);
                    const auto from = evl.source;
                    const auto sess = evl.extend;

                    auto res = plr->onRequest(evl.flag, evl.source, pkg->get());
                    shell->sendResponse(kFlag, from, sess, std::move(res));
                }
            }
            break;
            default: {
                ctx->fireEnvelope(std::move(evl));
            }
            break;
        }
    }
}
