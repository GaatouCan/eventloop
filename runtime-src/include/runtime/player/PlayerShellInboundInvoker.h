#pragma once

#include "runtime.export.h"

#include <memory>
#include <actor/ActorShellInboundInvoker.h>


namespace uranus::runtime {

    using std::shared_ptr;
    using actor::ActorShellInboundInvoker;

    class PlayerChannel;

    class RUNTIME_API PlayerShellInboundInvoker : public virtual ActorShellInboundInvoker {

    public:
        PlayerShellInboundInvoker();
        ~PlayerShellInboundInvoker() override;

        virtual void FireChannelRebind(const shared_ptr<PlayerChannel> &ch) = 0;
    };
}
