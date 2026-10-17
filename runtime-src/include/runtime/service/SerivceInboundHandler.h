#pragma once

#include "runtime/runtime.export.h"

#include <actor/service/ServiceShellInboundHandler.h>

namespace uranus::runtime {

    using actor::ServiceShellHandlerContext;
    using actor::ServiceShellInboundHandler;
    using actor::Package;
    using actor::DataAsset;
    using actor::Envelope;
    using PackageUnique = Package::PackageUnique;

    class RUNTIME_API ServiceInboundHandler final : public ServiceShellInboundHandler {
    public:
        [[nodiscard]] int GetInboundMask() const override;

        void OnServiceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) override;

        void OnShellActive(ServiceShellHandlerContext *ctx) override;
        void OnShellInactive(ServiceShellHandlerContext *ctx) override;

        void OnHandleEnvelope(ServiceShellHandlerContext *ctx, Envelope &&evl) override;

        void OnExceptionCaught(ServiceShellHandlerContext *ctx, const std::exception &e) override;
    };
}
