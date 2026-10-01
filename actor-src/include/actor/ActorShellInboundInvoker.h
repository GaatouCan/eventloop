#pragma once

#include "Envelope.h"

#include <exception>

namespace uranus::actor {

    using std::exception;

    class ACTOR_API ActorShellInboundInvoker {

    public:
        ActorShellInboundInvoker();
        virtual ~ActorShellInboundInvoker();

        virtual void FireShellInitial() = 0;
        virtual void FireShellActive() = 0;
        virtual void FireShellInactive() = 0;

        virtual void FireEnvelope(Envelope &&evl) = 0;

        virtual void FireExceptionCaught(const exception &e) = 0;
    };
}
