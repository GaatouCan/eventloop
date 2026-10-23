#include "actor/player/AbstractPlayer.h"
#include "actor/player/PlayerShell.h"
#include "actor/service/ServiceID.h"

namespace uranus::actor {
    AbstractPlayer::AbstractPlayer(PlayerShell *shell)
        : BasePlayer(shell) {
    }

    AbstractPlayer::~AbstractPlayer() {
    }

    PlayerID AbstractPlayer::GetPlayerID() const {
        if (const auto *shell = dynamic_cast<PlayerShell *>(GetActorContext())) {
            return shell->GetPlayerID();
        }
        return kInvalidPlayerID;
    }

    void AbstractPlayer::SendToClient(PackageUnique &&pkg) const {
        constexpr auto kFlag = static_cast<int>(EnvelopeFlag::kFromPlayer) | static_cast<int>(EnvelopeFlag::kToClient);
        GetActorContext()->SendPackage(kFlag, kInvalidPlayerID, std::move(pkg));
    }

    void AbstractPlayer::SendToService(const ServiceID sid, PackageUnique &&pkg) const {
        constexpr auto kFlag = static_cast<int>(EnvelopeFlag::kFromPlayer) | static_cast<int>(EnvelopeFlag::kToService);
        GetActorContext()->SendPackage(kFlag, sid, std::move(pkg));
    }
}
