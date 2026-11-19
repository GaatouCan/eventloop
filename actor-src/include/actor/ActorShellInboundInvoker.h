#pragma once

#include "actor/Envelope.h"

#include <exception>
#include <system_error>


namespace uranus::actor {

    using std::exception;

    class ACTOR_API ActorShellInboundInvoker {

    public:
        ActorShellInboundInvoker();
        virtual ~ActorShellInboundInvoker();

        virtual void fireShellActive() = 0;
        virtual void fireShellInactive() = 0;

        virtual void fireEnvelope(Envelope &&evl) = 0;

        virtual void fireErrorCode(std::error_code ec) = 0;
        virtual void fireException(const exception &e) = 0;
    };
}
