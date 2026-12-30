#pragma once

#include "actor/actor.export.h"

#include <pipeline/PipelineHandler.h>


namespace uranus::actor {

    using pipeline::PipelineHandler;

    enum class ActorShellHandlerMask {
        kActive         = 1,
        kInactive       = 1 << 1,
        kReceived       = 1 << 2,
        kBeginProcess   = 1 << 3,
        kAfterProcess   = 1 << 4,
        kDispose        = 1 << 5,
        kException      = 1 << 15,
        kErrorCode      = 1 << 16,
        kSendPackage    = 1 << 17,
        kSendRequest    = 1 << 18,
        kSendResponse   = 1 << 19,
    };

    class ACTOR_API ActorShellHandler : public PipelineHandler {

    public:
        ActorShellHandler();
        ~ActorShellHandler() override;
    };

    template<class T>
    concept ActorShellHandlerType = std::derived_from<T, ActorShellHandler>;
}
