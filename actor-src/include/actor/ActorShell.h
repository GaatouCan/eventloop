#pragma once

#include "actor/ActorContext.h"
#include "actor/Envelope.h"

#include <eventloop/Executor.h>


namespace uranus::actor {

    using eventloop::Executor;

    class BaseActor;

    class ACTOR_API ActorShell : public ActorContext, public virtual Executor<Envelope> {

    public:
        ActorShell();
        ~ActorShell() override;

        virtual void pushEnvelope(Envelope &&) = 0;
        virtual void runInThread(Runnable &&) = 0;

        [[nodiscard]] virtual BaseActor *getActor() const = 0;
    };
}
