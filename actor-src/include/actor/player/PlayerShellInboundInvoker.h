#pragma once

#include "actor/ActorShellInboundInvoker.h"

#include <memory>


namespace uranus::actor {

    class PlayerChannel;
    class DataAsset;

    using std::shared_ptr;

    class ACTOR_API PlayerShellInboundInvoker : public virtual ActorShellInboundInvoker {

    public:
        PlayerShellInboundInvoker();
        ~PlayerShellInboundInvoker() override;

        virtual void FirePlayerInitial(const shared_ptr<PlayerChannel> &ch, DataAsset *data) = 0;
        virtual void FireChannelRebind(const shared_ptr<PlayerChannel> &ch) = 0;
    };
}
