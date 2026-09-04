#pragma once

#include "network.export.h"


namespace uranus::network {

    class NETWORK_API ChannelOutboundInvoker {

    public:
        ChannelOutboundInvoker();
        virtual ~ChannelOutboundInvoker();

        virtual void Connect() = 0;
        virtual void Close() = 0;
    };
}
