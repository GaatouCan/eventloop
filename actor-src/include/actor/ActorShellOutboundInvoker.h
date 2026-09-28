#pragma once

#include "Package.h"

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;

    class GameWorld;

    class ACTOR_API ActorShellOutboundInvoker {

    public:
        ActorShellOutboundInvoker();
        virtual ~ActorShellOutboundInvoker();

        [[nodiscard]] virtual GameWorld *GetWorld() const = 0;

        virtual void SendPackage(int flag, int64_t target, PackageUnique &&pkg) = 0;
    };
}
