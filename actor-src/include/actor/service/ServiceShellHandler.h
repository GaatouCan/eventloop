#pragma once

#include "actor/ActorShellHandler.h"

namespace uranus::actor {

    enum class ServiceShellHandlerMask {
        kInitial = 1,
        kActive = 1 << 1,
        kInactive = 1 << 2,
        kReceived = 1 << 3,
        kException = 1 << 10,
        kSendPackage = 1 << 11,
        kSendRequest = 1 << 12,
        kSendResponse = 1 << 13,
    };


    class ACTOR_API ServiceShellHandler : public ActorShellHandler {

    public:
        ServiceShellHandler();
        ~ServiceShellHandler() override;
    };
}
