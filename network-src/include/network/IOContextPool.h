#pragma once

#include "network/network.export.h"

#include <asio/io_context.hpp>
#include <common/noncopy.h>

namespace uranus::network {

    using asio::io_context;

    class NETWORK_API IOContextPool {

    public:
        IOContextPool();
        virtual ~IOContextPool();

        DISABLE_COPY_MOVE(IOContextPool);

        virtual void start(size_t threadNum) = 0;
        virtual void stop() = 0;

        virtual io_context &getIOContext() = 0;
    };
}
