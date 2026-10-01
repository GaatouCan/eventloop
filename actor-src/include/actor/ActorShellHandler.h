#pragma once

#include "actor.export.h"

#include <pipeline/PipelineHandler.h>


namespace uranus::actor {

    using pipeline::PipelineHandler;

    class ACTOR_API ActorShellHandler : public PipelineHandler {

    public:
        ActorShellHandler();
        ~ActorShellHandler() override;
    };

    template<class T>
    concept ActorShellHandlerType = std::derived_from<T, ActorShellHandler>;
}
