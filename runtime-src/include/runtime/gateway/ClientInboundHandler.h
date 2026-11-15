#pragma once

#include "runtime.export.h"

#include <actor/Package.h>
#include <network/ChannelInboundAdapter.h>

namespace uranus::actor::player {
    class PlayerShell;
}

namespace uranus::runtime {

    using network::ChannelInboundAdapter;
    using network::ChannelHandlerContext;
    using actor::Package;
    using actor::player::PlayerShell;
    using PackageUnique = Package::PackageUnique;
    using asio::awaitable;
    using std::weak_ptr;
    using std::shared_ptr;

    class RUNTIME_API ClientInboundHandler final : public ChannelInboundAdapter<Package> {

    public:
        [[nodiscard]] int GetInboundMask() const override;

        awaitable<void> ChannelRead(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) override;
        void HandleErrorCode(ChannelHandlerContext<Package> *ctx, std::error_code ec) override;
        void CaughtException(ChannelHandlerContext<Package> *ctx, const std::exception &e) override;

    private:
        weak_ptr<PlayerShell> player_;
    };
}
