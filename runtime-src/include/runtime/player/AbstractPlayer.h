#pragma once

#include "runtime/runtime.export.h"

#include <actor/player/BasePlayer.h>
#include <actor/service/ServiceID.h>

namespace uranus::runtime {

    using actor::ActorContext;
    using actor::player::BasePlayer;
    using actor::player::PlayerID;
    using actor::service::ServiceID;
    using PackageUnique = actor::Package::PackageUnique;


    class RUNTIME_API AbstractPlayer : public BasePlayer {

    public:
        explicit AbstractPlayer(ActorContext *ctx);
        ~AbstractPlayer() override;

        [[nodiscard]] PlayerID getPlayerID() const;

        void sendToService(const ServiceID &sid, PackageUnique &&pkg) const;
        void sendToClient(PackageUnique &&pkg) const;
    };
}
