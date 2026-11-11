#pragma once

#include "network.export.h"

#include <asio/ip/address.hpp>
#include <common/noncopy.h>


namespace uranus::network {

    class NETWORK_API BaseChannel {

        friend class ServerBootstrap;

    public:
        BaseChannel();
        virtual ~BaseChannel();

        DISABLE_COPY_MOVE(BaseChannel)

        [[nodiscard]] virtual asio::ip::address getRemoteAddress() const = 0;
        [[nodiscard]] virtual uint16_t getRemotePort() const = 0;

    private:
        virtual void connect() = 0;
    };
}
