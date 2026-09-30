#pragma once

#include "ChannelHandler.h"
#include "ChannelInboundInvoker.h"
#include "ChannelOutboundInvoker.h"

#include <pipeline/PipelineHandlerContext.h>

namespace uranus::network {

    using pipeline::PipelineHandlerContext;

    template<MessageType T>
    class AbstractChannel;

    template<MessageType T>
    class ChannelHandlerContext : public virtual PipelineHandlerContext<ChannelHandler<T> >,
                                  public virtual ChannelInboundInvoker<T>,
                                  public virtual ChannelOutboundInvoker<T> {
    public:
        [[nodiscard]] virtual AbstractChannel<T> *GetChannel() const = 0;
        [[nodiscard]] virtual TcpSocket *GetSocket() const = 0;
    };
}
