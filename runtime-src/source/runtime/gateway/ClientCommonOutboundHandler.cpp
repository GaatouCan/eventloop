#include "runtime/gateway/ClientCommonOutboundHandler.h"
#include "runtime/login/LoginProtocol.h"

#include <network/AbstractChannel.h>
#include <network/ChannelHandlerContext.h>

#include <spdlog/spdlog.h>

namespace uranus::runtime {
    using network::ChannelHandlerMask;

    int ClientCommonOutboundHandler::getOutboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kWrite);
    }

    awaitable<void> ClientCommonOutboundHandler::write(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) {
        auto *ch = ctx->channel();
        const auto id = pkg->getID();

        co_await ctx->writeImmediately(std::move(pkg));

        switch (static_cast<LoginProtocol>(id)) {
            case LoginProtocol::kLoginFailure: {
                SPDLOG_WARN("Client from [{}] login repeated", ch->getRemoteAddress().to_string());
                ch->disconnect();
            }
            break;
            case LoginProtocol::kLoginRepeated: {
                SPDLOG_WARN("Client from [{}] login failed", ch->getRemoteAddress().to_string());
                ch->disconnect();
            }
            break;
            case LoginProtocol::kLogoutResponse: {
                SPDLOG_INFO("Client from [{}] request to logout", ch->getRemoteAddress().to_string());
                ch->disconnect();
            }
            break;
            default: break;
        }
    }
}
