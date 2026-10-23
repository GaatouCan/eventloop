#pragma once

#include "actor/BasePlayer.h"
#include "actor/Package.h"

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;

    class PlayerShell;
    struct ServiceID;

    class ACTOR_API AbstractPlayer : public BasePlayer {

    public:
        explicit AbstractPlayer(PlayerShell *shell);
        ~AbstractPlayer() override;

        [[nodiscard]] PlayerID GetPlayerID() const;

    protected:
        void SendToClient(PackageUnique &&pkg) const;
        void SendToService(ServiceID sid, PackageUnique &&pkg) const;
    };
}
