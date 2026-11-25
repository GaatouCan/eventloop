#pragma once

#include "runtime/runtime.export.h"

#include <system_error>
#include <actor/service/ServiceShellOutboundHandler.h>


namespace uranus::runtime {

    using std::error_code;

    using actor::service::ServiceShellHandlerContext;
    using actor::ActorShellHandlerContext;
    using actor::service::ServiceShellOutboundHandler;
    using actor::Package;
    using PackageUnique = Package::PackageUnique;

    class RUNTIME_API ServiceCommonOutboundHandler final : public ServiceShellOutboundHandler {

    public:
        [[nodiscard]] int getOutboundMask() const override;

        void sendPackage(ActorShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) override;
        error_code sendRequest(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void sendResponse(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
    };
}
