#pragma once

#include "network/Channel.h"
#include "network/ChannelHandler.h"
#include "network/ChannelInboundInvoker.h"

#include <pipeline/Pipeline.h>

namespace uranus::network {

    using pipeline::Pipeline;

    template<MessageType T>
    class AbstractChannel;

    template<MessageType T>
    class ChannelPipeline : public virtual Pipeline<ChannelHandler<T>>,
                            public virtual ChannelInboundInvoker<T>,
                            public virtual ChannelOutboundInvoker<T> {
    public:
        [[nodiscard]] virtual AbstractChannel<T> *channel() const = 0;
    };
}
