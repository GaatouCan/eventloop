#include "runtime/player/AbstractPlayer.h"

#include <actor/ActorContext.h>
#include <actor/Envelope.h>
#include <actor/player/PlayerShell.h>

namespace uranus::runtime {

    using actor::EnvelopeFlag;
    using actor::player::PlayerShell;

    const common::AttributeKey<bool> kPlayerLoadCompleted;

    AbstractPlayer::AbstractPlayer(ActorContext *ctx)
        : BasePlayer(ctx) {
    }

    AbstractPlayer::~AbstractPlayer() = default;

    PlayerID AbstractPlayer::getPlayerID() const {
        if (const auto *shell = dynamic_cast<PlayerShell *>(getContext())) {
            return shell->getPlayerID();
        }
        return actor::player::kInvalidPlayerID;
    }

    void AbstractPlayer::sendToService(const ServiceID &sid, PackageUnique &&pkg) const {
        constexpr static auto kFlag = (int)EnvelopeFlag::kFromPlayer | (int)EnvelopeFlag::kToService;
        getContext()->sendPackage(kFlag, sid, std::move(pkg));
    }

    void AbstractPlayer::sendToClient(PackageUnique &&pkg) const {
        constexpr static auto kFlag = (int)EnvelopeFlag::kFromPlayer | (int)EnvelopeFlag::kToClient;
        getContext()->sendPackage(kFlag, getPlayerID(), std::move(pkg));
    }
}
