#pragma once

#include "runtime/runtime.export.h"

#include <actor/player/PlayerID.h>
#include <actor/service/BaseService.h>


namespace uranus::runtime {

    using actor::ActorContext;
    using actor::service::BaseService;
    using actor::service::ServiceID;
    using actor::player::PlayerID;
    using PackageUnique = actor::Package::PackageUnique;

    class RUNTIME_API AbstractService : public BaseService {

    public:
        explicit AbstractService(ActorContext* ctx);
        ~AbstractService() override;

        [[nodiscard]] ServiceID getServiceID() const;

        void sendToService(const ServiceID &sid, PackageUnique &&pkg) const;
        void sendToPlayer(const PlayerID &pid, PackageUnique &&pkg) const;
        void sendToClient(const PlayerID &pid, PackageUnique &&pkg) const;
    };
}