#include "runtime/gateway/ClientInboundHandler.h"

namespace uranus::runtime {
    using network::ChannelHandlerMask;

    int ClientInboundHandler::GetInboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kActive) |
               static_cast<int>(ChannelHandlerMask::kInactive) |
               static_cast<int>(ChannelHandlerMask::kRead) |
               static_cast<int>(ChannelHandlerMask::kException);
    }

    void ClientInboundHandler::ChannelActive(ChannelHandlerContext<Package> *ctx) {
    }

    void ClientInboundHandler::ChannelInactive(ChannelHandlerContext<Package> *ctx) {
    }

    awaitable<void> ClientInboundHandler::ChannelRead(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) {
        // TODO
        co_return;
    }

    void ClientInboundHandler::CaughtException(ChannelHandlerContext<Package> *ctx, const std::exception &e) {
    }
}
