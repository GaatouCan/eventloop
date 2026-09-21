#pragma once

#include "ChannelInboundHandler.h"
#include "ChannelOutboundHandler.h"

namespace uranus::network {

    template<MessageType T>
    class ChannelDeluxeHandler : public ChannelInboundHandler<T>, public ChannelOutboundHandler<T> {

    };
}
