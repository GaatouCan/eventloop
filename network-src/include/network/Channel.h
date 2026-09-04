#pragma once

#include "ChannelOUtboundInvoker.h"

#include <common/AttributeMap.h>
#include <common/noncopy.h>


namespace uranus::network {

    class NETWORK_API Channel : public virtual AttributeMap, public ChannelOutboundInvoker {

    public:
        Channel();
        ~Channel() override;

        DISABLE_COPY_MOVE(Channel)
    };
}
