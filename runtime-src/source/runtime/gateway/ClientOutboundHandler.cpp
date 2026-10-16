#include "runtime/gateway/ClientOutboundHandler.h"

namespace uranus::runtime {

    using network::ChannelHandlerMask;

    int ClientOutboundHandler::GetInboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kWrite);
    }

    awaitable<void> ClientOutboundHandler::Write(ChannelHandlerContext<Package> *ctx, PackageUnique &&msg) {
        // TODO
        co_return;
    }
}
