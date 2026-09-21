#pragma once

#include "BaseChannel.h"
#include "ChannelOutboundInvoker.h"

#include <common/AttributeMap.h>

namespace uranus::network {

    template<MessageType T>
    class ChannelPipeline;

    template<MessageType T>
    class Channel : public BaseChannel, public virtual AttributeMap, public ChannelOutboundInvoker<T> {

    public:
        virtual TcpSocket *GetSocket() noexcept = 0;
        [[nodiscard]] virtual ChannelPipeline<T> *GetPipeline() const = 0;
    };
}
