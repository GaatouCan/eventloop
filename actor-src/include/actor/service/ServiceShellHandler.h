#pragma once

#include "actor/ActorShellHandler.h"

namespace uranus::actor::service {

    enum class ServiceShellHandlerMask {
        kActive         = static_cast<int>(ActorShellHandlerMask::kActive),
        kInactive       = static_cast<int>(ActorShellHandlerMask::kInactive),
        kReceived       = static_cast<int>(ActorShellHandlerMask::kReceived),
        kBeginProcess   = static_cast<int>(ActorShellHandlerMask::kBeginProcess),
        kAfterProcess   = static_cast<int>(ActorShellHandlerMask::kAfterProcess),
        kDispose        = static_cast<int>(ActorShellHandlerMask::kDispose),
        kInitial        = 1 << 6,
        kException      = static_cast<int>(ActorShellHandlerMask::kException),
        kErrorCode      = static_cast<int>(ActorShellHandlerMask::kErrorCode),
        kSendPackage    = static_cast<int>(ActorShellHandlerMask::kSendPackage),
        kSendRequest    = static_cast<int>(ActorShellHandlerMask::kSendRequest),
        kSendResponse   = static_cast<int>(ActorShellHandlerMask::kSendResponse),
    };


    class ACTOR_API ServiceShellHandler : public virtual ActorShellHandler {

    public:
        ServiceShellHandler();
        ~ServiceShellHandler() override;
    };
}
