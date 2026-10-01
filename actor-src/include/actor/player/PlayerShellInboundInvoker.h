#pragma once

#include "actor/ActorShellInboundInvoker.h"

#include <memory>


namespace uranus::actor {

    using std::shared_ptr;

    class PlayerChannel;

    class ACTOR_API PlayerShellInboundInvoker : public virtual ActorShellInboundInvoker {

    public:
        PlayerShellInboundInvoker();
        ~PlayerShellInboundInvoker() override;

        virtual void FirePlayerInitial(const shared_ptr<PlayerChannel> &ch) = 0;
        virtual void FireChannelRebind(const shared_ptr<PlayerChannel> &ch) = 0;
    };
}
