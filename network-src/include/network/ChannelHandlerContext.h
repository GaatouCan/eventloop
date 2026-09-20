#pragma once

#include "ChannelHandler.h"
#include "ChannelInboundInvoker.h"
#include "ChannelOutboundInvoker.h"

#include <pipeline/PipelineHandlerContext.h>

namespace uranus::network {
    using pipeline::PipelineHandlerContext;

    template<PacketType T>
    class ChannelHandlerContext : public virtual PipelineHandlerContext<ChannelHandler<T> >,
                                  public ChannelInboundInvoker<T>,
                                  public ChannelOutboundInvoker<T> {
    };
}
