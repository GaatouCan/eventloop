#pragma once

#include "ChannelHandler.h"
#include "ChannelInboundInvoker.h"
#include "ChannelOutboundInvoker.h"

#include <pipeline/Pipeline.h>

namespace uranus::network {

    using pipeline::Pipeline;

    template<PacketType T>
    class ChannelPipeline : public virtual Pipeline<ChannelHandler<T> >,
                            public ChannelInboundInvoker<T>,
                            public ChannelOutboundInvoker<T> {

    };
}
