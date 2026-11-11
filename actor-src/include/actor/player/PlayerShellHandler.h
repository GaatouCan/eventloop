#pragma once

#include "actor/ActorShellHandler.h"


namespace uranus::actor::player {

    enum class PlayerShellHandlerMask {
        kActive         = static_cast<int>(ActorShellHandlerMask::kActive),
        kInactive       = static_cast<int>(ActorShellHandlerMask::kInactive),
        kReceived       = static_cast<int>(ActorShellHandlerMask::kReceived),
        kInitial        = 1 << 3,
        kRebind         = 1 << 4,
        kException      = static_cast<int>(ActorShellHandlerMask::kException),
        kErrorCode      = static_cast<int>(ActorShellHandlerMask::kErrorCode),
        kSendPackage    = static_cast<int>(ActorShellHandlerMask::kSendPackage),
        kSendRequest    = static_cast<int>(ActorShellHandlerMask::kSendRequest),
        kSendResponse   = static_cast<int>(ActorShellHandlerMask::kSendResponse),
    };

    class ACTOR_API PlayerShellHandler : public virtual ActorShellHandler {

    public:
        PlayerShellHandler();
        ~PlayerShellHandler() override;
    };
}
