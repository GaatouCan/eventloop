#pragma once

#include "ActorContext.h"
#include "Envelope.h"

#include <eventloop/Executor.h>


namespace uranus::actor {
    
    using eventloop::Executor;

    class ACTOR_API ActorShell : public ActorContext, public virtual Executor<Envelope> {
    public:
        ActorShell();
        ~ActorShell() override;

        void PushEnvelope(Envelope &&evl);
    };
}
