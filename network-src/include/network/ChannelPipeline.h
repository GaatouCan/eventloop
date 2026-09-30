#pragma once

#include "ChannelHandler.h"
#include "ChannelInboundInvoker.h"
#include "ChannelOutboundInvoker.h"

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
        [[nodiscard]] virtual AbstractChannel<T> *GetChannel() const = 0;
    };
}
