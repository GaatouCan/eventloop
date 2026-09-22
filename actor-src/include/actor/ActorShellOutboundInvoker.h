#pragma once

#include "Package.h"

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;

    class ACTOR_API ActorShellOutboundInvoker {

    public:
        ActorShellOutboundInvoker();
        virtual ~ActorShellOutboundInvoker();

        virtual void SendPackage(int flag, int64_t target, PackageUnique &&pkg) = 0;
    };
}
