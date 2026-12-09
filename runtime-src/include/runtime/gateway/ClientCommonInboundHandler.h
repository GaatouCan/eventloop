#pragma once

#include "runtime/runtime.export.h"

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
    using std::error_code;
    using std::exception_ptr;

    class RUNTIME_API ClientCommonInboundHandler final : public ChannelInboundAdapter<Package> {

    public:
        [[nodiscard]] int getInboundMask() const override;

        awaitable<void> channelRead(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) override;
        void handleErrorCode(ChannelHandlerContext<Package> *ctx, error_code ec) override;
        void caughtException(ChannelHandlerContext<Package> *ctx, exception_ptr ex) noexcept override;

    private:
        weak_ptr<PlayerShell> player_;
    };
}
