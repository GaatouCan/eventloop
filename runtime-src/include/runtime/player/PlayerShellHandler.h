#pragma once

#include "runtime.export.h"

#include <actor/ActorShellHandler.h>

namespace uranus::runtime {

    using actor::ActorShellHandler;

    enum class PlayerShellHandlerMask {
        kActive = 1,
        kInactive = 1 << 1,
        kReceived = 1 << 2,
        kRebind = 1 << 3,
        kException = 1 << 10,
        kSend = 1 << 11,
    };

    class RUNTIME_API PlayerShellHandler : public ActorShellHandler {

    public:
        PlayerShellHandler();
        ~PlayerShellHandler() override;
    };
}
