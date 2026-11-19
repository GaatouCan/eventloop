#pragma once

#include "runtime/runtime.export.h"

#include <actor/Package.h>
#include <network/ChannelInboundAdapter.h>

namespace uranus::runtime {

    using network::ChannelInboundAdapter;
    using network::ChannelHandlerContext;
    using actor::Package;
    using PackageUnique = Package::PackageUnique;
    using asio::awaitable;


    class RUNTIME_API ClientLoginHandler final : public ChannelInboundAdapter<Package> {

    public:
        [[nodiscard]] int getInboundMask() const override;

        void channelActive(ChannelHandlerContext<Package> *ctx) override;
        void channelInactive(ChannelHandlerContext<Package> *ctx) override;

        awaitable<void> channelRead(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) override;
    };
}

