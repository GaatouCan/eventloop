#include "runtime/player/AbstractPlayer.h"

#include <actor/ActorContext.h>
#include <actor/Envelope.h>
#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShell.h>

namespace uranus::runtime {

    using actor::Envelope;
    using actor::EnvelopeFlag;
    using actor::player::PlayerShell;
    using actor::player::PlayerChannel;

    AbstractPlayer::AbstractPlayer(ActorContext *ctx)
        : BasePlayer(ctx) {
    }

    AbstractPlayer::~AbstractPlayer() {
    }

    void AbstractPlayer::sendToService(const ServiceID &sid, PackageUnique &&pkg) const {
        constexpr static auto kFlag = (int)EnvelopeFlag::kFromPlayer | (int)EnvelopeFlag::kToService;
        getContext()->sendPackage(kFlag, sid, std::move(pkg));
    }

    void AbstractPlayer::sendToClient(PackageUnique &&pkg) const {
        const auto *shell = dynamic_cast<PlayerShell *>(getContext());
        if (shell == nullptr)
            return;

        const auto channel = shell->getBoundChannel();
        if (channel == nullptr)
            return;

        channel->write(std::move(pkg));
    }
}
