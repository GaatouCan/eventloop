#pragma once

#include "actor/BasePlayer.h"
#include "actor/Package.h"
#include "actor/service/ServiceID.h"

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;
    using std::string;

    class PlayerShell;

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
