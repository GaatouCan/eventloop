#pragma once

#include "network.export.h"

#include <common/noncopy.h>
#include <asio/io_context.hpp>

namespace uranus::network {

    using IOContext = asio::io_context;

    class NETWORK_API IOContextPool {

    public:
        IOContextPool();
        virtual ~IOContextPool();

        DISABLE_COPY_MOVE(IOContextPool);

        virtual void Start(size_t threadNum) = 0;
        virtual void Stop() = 0;

        virtual IOContext &GetIOContext() = 0;
    };
}
