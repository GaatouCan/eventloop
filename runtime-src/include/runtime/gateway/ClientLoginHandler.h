#pragma once

#include "runtime.export.h"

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
        [[nodiscard]] int GetInboundMask() const override;

        void ChannelActive(ChannelHandlerContext<Package> *ctx) override;
        void ChannelInactive(ChannelHandlerContext<Package> *ctx) override;

        awaitable<void> ChannelRead(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) override;
    };
}


