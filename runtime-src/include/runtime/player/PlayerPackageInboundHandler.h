#pragma once

#include "runtime/runtime.export.h"

#include <actor/player/PlayerShellInboundAdapter.h>


namespace uranus::runtime {

    using actor::Envelope;
    using actor::ActorShellHandlerContext;
    using actor::player::PlayerShellInboundAdapter;

    class RUNTIME_API PlayerPackageInboundHandler final : public PlayerShellInboundAdapter {

    public:
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;
    };
}
