#pragma once

#include "actor.export.h"

#include <pipeline/PipelineHandler.h>

namespace uranus::actor {

    using pipeline::PipelineHandler;

    enum class ActorShellHandlerType {
        kActive = 1,
        kInactive = 1 << 1,
        kReceived = 1 << 2,
        kException = 1 << 10,
        kSend = 1 << 11,
    };

    class ACTOR_API ActorShellHandler : public PipelineHandler {

    public:
        ActorShellHandler();
        ~ActorShellHandler() override;
    };
}
