#pragma once

#include "actor/BaseService.h"
#include "actor/Package.h"
#include "actor/player/PlayerID.h"

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;

    class ServiceShell;

    class ACTOR_API AbstractService : public BaseService {

    public:
        explicit AbstractService(ServiceShell *shell);
        ~AbstractService() override;

        [[nodiscard]] ServiceID GetServiceID() const;

    protected:
        void SendToClient(PlayerID pid, PackageUnique &&pkg) const;
        void SendToPlayer(PlayerID pid, PackageUnique &&pkg) const;

        void SendToService(ServiceID sid, PackageUnique &&pkg) const;
    };
}
