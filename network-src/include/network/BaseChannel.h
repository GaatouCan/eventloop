#pragma once

#include "network/network.export.h"

#include <asio/ip/address.hpp>
#include <common/noncopy.h>


namespace uranus::network {

    class NETWORK_API BaseChannel {

    public:
        BaseChannel();
        virtual ~BaseChannel();

        DISABLE_COPY_MOVE(BaseChannel)

        virtual void connect() = 0;

        [[nodiscard]] virtual asio::ip::address getRemoteAddress() const = 0;
        [[nodiscard]] virtual uint16_t getRemotePort() const = 0;
    };
}
