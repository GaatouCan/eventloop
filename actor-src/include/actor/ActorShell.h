#pragma once

#include "ActorContext.h"
#include "Envelope.h"

#include <memory>

namespace uranus::actor {

    using std::shared_ptr;
    using std::make_shared;
    using std::enable_shared_from_this;

    class BaseActor;

    class ACTOR_API ActorShell : public ActorContext, public enable_shared_from_this<ActorShell> {

    public:
        ActorShell();
        ~ActorShell() override;

        virtual void pushEnvelope(Envelope &&) = 0;

        [[nodiscard]] virtual BaseActor *getActor() const = 0;
    };
}
