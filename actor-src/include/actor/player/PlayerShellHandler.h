#pragma once

#include "actor/ActorShellHandler.h"


namespace uranus::actor {

    enum class PlayerShellHandlerMask {
        kInitial = 1,
        kActive = 1 << 1,
        kInactive = 1 << 2,
        kReceived = 1 << 3,
        kRebind = 1 << 4,
        kException = 1 << 10,
        kSend = 1 << 11,
        kCreateTimer = 1 << 12,
        kCancelTimer = 1 << 13,
    };

    class ACTOR_API PlayerShellHandler : public ActorShellHandler {

    public:
        PlayerShellHandler();
        ~PlayerShellHandler() override;
    };
}
