#pragma once

#include "actor/ActorShellHandler.h"

namespace uranus::actor {

    class ACTOR_API ServiceShellHandler : public ActorShellHandler {

    public:
        ServiceShellHandler();
        ~ServiceShellHandler() override;
    };
}
