#pragma once

#include "ChannelHandler.h"
#include "ChannelInboundInvoker.h"
#include "ChannelOutboundInvoker.h"

#include <pipeline/Pipeline.h>

namespace uranus::network {

    using pipeline::Pipeline;

    template<PacketType T>
    class AbstractChannel;

    template<PacketType T>
    class ChannelPipeline : public virtual Pipeline<ChannelHandler<T> >,
                            public ChannelInboundInvoker<T>,
                            public ChannelOutboundInvoker<T> {
    public:
        [[nodiscard]] virtual AbstractChannel<T> *GetChannel() const = 0;
    };
}
