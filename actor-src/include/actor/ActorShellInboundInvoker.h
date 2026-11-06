#pragma once

#include "Envelope.h"

#include <exception>
#include <system_error>

namespace uranus::actor {

    using std::exception;

    class ACTOR_API ActorShellInboundInvoker {

    public:
        ActorShellInboundInvoker();
        virtual ~ActorShellInboundInvoker();

        virtual void FireShellActive() = 0;
        virtual void FireShellInactive() = 0;

        virtual void FireEnvelope(Envelope &&evl) = 0;

        virtual void FireErrorCode(std::error_code ec) = 0;
        virtual void FireExceptionCaught(const exception &e) = 0;
    };
}
