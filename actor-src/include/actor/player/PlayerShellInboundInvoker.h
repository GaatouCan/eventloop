#pragma once

#include "actor/ActorShellInboundInvoker.h"


namespace uranus::actor {
    class DataAsset;
}

namespace uranus::actor::player {

    class PlayerChannel;

    using std::shared_ptr;

    class ACTOR_API PlayerShellInboundInvoker : public virtual ActorShellInboundInvoker {

    public:
        PlayerShellInboundInvoker();
        ~PlayerShellInboundInvoker() override;

        virtual void firePlayerInitial(const shared_ptr<PlayerChannel> &ch, DataAsset *data) = 0;
        virtual void fireChannelRebind(const shared_ptr<PlayerChannel> &ch) = 0;
    };
}
