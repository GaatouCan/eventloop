#pragma once

#include "runtime/runtime.export.h"

#include <actor/service/ServiceShellInboundAdapter.h>


namespace uranus::runtime {

    using actor::Envelope;
    using actor::ActorShellHandlerContext;
    using actor::service::ServiceShellInboundAdapter;

    class RUNTIME_API ServicePackageInboundHandler final : public ServiceShellInboundAdapter {

    public:
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;
    };
}
