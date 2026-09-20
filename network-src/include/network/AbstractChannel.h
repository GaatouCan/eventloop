#pragma once

#include "Channel.h"
#include "ChannelOutboundInvoker.h"

#include <common/DefaultAttributeMap.h>

namespace uranus::network {

    template<PacketType T>
    class AbstractChannel : public Channel, public DefaultAttributeMap, public ChannelOutboundInvoker<T> {

    public:
        using Wrapper = PacketTraits<T>::Wrapper;

    };
}
