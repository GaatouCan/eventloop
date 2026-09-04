#pragma once

#include "network.export.h"

#include <common/AttributeMap.h>
#include <common/noncopy.h>


namespace uranus::network {

    class NETWORK_API Channel : public virtual AttributeMap {

    public:
        Channel();
        ~Channel() override;

        DISABLE_COPY_MOVE(Channel)
    };
}
