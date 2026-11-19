#pragma once

#include "actor/ActorShellHandler.h"
#include "actor/Package.h"

#include <system_error>

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;
    using std::error_code;

    class ActorShellHandlerContext;

    class ACTOR_API ActorShellOutboundHandler : public virtual ActorShellHandler {

    public:
        ActorShellOutboundHandler();
        ~ActorShellOutboundHandler() override;

        [[nodiscard]] int getInboundMask() const override { return 0; }

        virtual void sendPackage(ActorShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) = 0;
        virtual error_code sendRequest(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique&& pkg) = 0;
        virtual void sendResponse(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique&& pkg) = 0;
    };
}
