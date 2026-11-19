#pragma once

#include "network/ChannelInboundHandler.h"
#include "network/ChannelOutboundHandler.h"

namespace uranus::network {

    template<MessageType T>
    class ChannelDeluxeHandler : public ChannelInboundHandler<T>, public ChannelOutboundHandler<T> {

    };
}
