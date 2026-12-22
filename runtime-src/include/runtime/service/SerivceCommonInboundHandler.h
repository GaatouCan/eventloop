#pragma once

#include "runtime/runtime.export.h"

#include <actor/service/ServiceShellInboundHandler.h>

namespace uranus::runtime {

    using std::error_code;
    using std::exception_ptr;
    using actor::service::ServiceShellHandlerContext;
    using actor::service::ServiceShellInboundHandler;
    using actor::Package;
    using actor::DataAsset;
    using actor::Envelope;
    using actor::ActorShellHandlerContext;
    using PackageUnique = Package::PackageUnique;

    class RUNTIME_API ServiceCommonInboundHandler final : public ServiceShellInboundHandler {

    public:
        [[nodiscard]] int getInboundMask() const override;

        void serviceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) override;

        void actorShellActive(ActorShellHandlerContext *ctx) override;
        void actorShellInactive(ActorShellHandlerContext *ctx) override;

        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;
        void handleDispose(ActorShellHandlerContext *ctx, Envelope &&evl) override;

        void handleErrorCode(ActorShellHandlerContext *ctx, error_code ec) override;
        void caughtException(ActorShellHandlerContext *ctx, exception_ptr ex) noexcept override;
    };
}
