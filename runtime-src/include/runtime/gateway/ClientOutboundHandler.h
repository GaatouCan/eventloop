#pragma once

#include "runtime/runtime.export.h"

#include <actor/Package.h>
#include <network/ChannelOutboundHandler.h>

namespace uranus::runtime {

    using network::ChannelOutboundHandler;
    using network::ChannelHandlerContext;
    using actor::Package;
    using PackageUnique = Package::PackageUnique;
    using asio::awaitable;

    class RUNTIME_API ClientOutboundHandler : public ChannelOutboundHandler<Package> {

    public:
        [[nodiscard]] int GetOutboundMask() const override;
        awaitable<void> Write(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) override;
    };
}
