#pragma once

#include "runtime.export.h"

#include <actor/ActorShellOutboundInvoker.h>

namespace uranus::runtime {

    using actor::ActorShellOutboundInvoker;

    class PlayerShell;

    class RUNTIME_API PlayerShellOutboundInvoker : public virtual ActorShellOutboundInvoker {

    public:
        PlayerShellOutboundInvoker();
        ~PlayerShellOutboundInvoker() override;

        [[nodiscard]] virtual PlayerShell *GetPlayerShell() const = 0;
    };
}
