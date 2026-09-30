#pragma once

#include "PlayerShellInboundInvoker.h"

#include <actor/ActorShellPipeline.h>

namespace uranus::runtime {

    using actor::ActorShellPipeline;

    class PlayerShell;

    class RUNTIME_API PlayerShellPipeline : public ActorShellPipeline, public virtual PlayerShellInboundInvoker {

    public:
        PlayerShellPipeline();
        ~PlayerShellPipeline() override;

        [[nodiscard]] virtual PlayerShell *GetPlayerShell() const = 0;
    };
}
