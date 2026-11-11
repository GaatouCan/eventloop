#pragma once

#include "Channel.h"
#include "ChannelHandler.h"
#include "ChannelInboundInvoker.h"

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
        [[nodiscard]] virtual AbstractChannel<T> *channel() const = 0;
        [[nodiscard]] virtual TcpSocket *socket() const = 0;
    };
}
