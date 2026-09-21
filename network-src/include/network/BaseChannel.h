#pragma once

#include "network.export.h"
#include "common.h"

#include <common/noncopy.h>

namespace uranus::network {

    class NETWORK_API BaseChannel {

        friend class ServerBootstrap;

    public:
        BaseChannel();
        virtual ~BaseChannel();

        DISABLE_COPY_MOVE(BaseChannel)

        [[nodiscard]] virtual IPAddress GetRemoteAddress() const noexcept = 0;
        [[nodiscard]] virtual uint16_t GetRemotePort() const noexcept = 0;

    private:
        virtual void Connect() = 0;
    };
}
