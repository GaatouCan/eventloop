#pragma once

#include "runtime/runtime.export.h"

#include <actor/service/ServiceShellInboundHandler.h>

namespace uranus::runtime {

    using actor::ServiceShellHandlerContext;
    using actor::ServiceShellInboundHandler;
    using actor::Package;
    using actor::DataAsset;
    using actor::Envelope;
    using actor::ActorShellHandlerContext;
    using PackageUnique = Package::PackageUnique;

    class RUNTIME_API ServiceInboundHandler final : public ServiceShellInboundHandler {
    public:
        [[nodiscard]] int GetInboundMask() const override;

        void OnServiceInitial(ServiceShellHandlerContext *ctx, const DataAsset *data) override;

        void OnShellActive(ActorShellHandlerContext *ctx) override;
        void OnShellInactive(ActorShellHandlerContext *ctx) override;

        void OnHandleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;

        void OnExceptionCaught(ActorShellHandlerContext *ctx, const std::exception &e) override;
    };
}
