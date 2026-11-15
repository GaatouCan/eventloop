#include "runtime/gateway/ClientOutboundHandler.h"
#include "login/LoginProtocol.h"

#include <network/AbstractChannel.h>
#include <network/ChannelHandlerContext.h>

#include <spdlog/spdlog.h>

namespace uranus::runtime {
    using network::ChannelHandlerMask;

    int ClientOutboundHandler::GetOutboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kWrite);
    }

    awaitable<void> ClientOutboundHandler::Write(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) {
        auto *ch = ctx->GetChannel();
        const auto id = pkg->GetID();

        co_await ctx->WriteImmediately(std::move(pkg));

        switch (static_cast<LoginProtocol>(id)) {
            case LoginProtocol::kLoginFailure: {
                SPDLOG_WARN("Client from [{}] login repeated", ch->GetRemoteAddress().to_string());
                ch->Disconnect();
            }
            break;
            case LoginProtocol::kLoginRepeated: {
                SPDLOG_WARN("Client from [{}] login failed", ch->GetRemoteAddress().to_string());
                ch->Disconnect();
            }
            break;
            case LoginProtocol::kLogoutResponse: {
                SPDLOG_INFO("Client from [{}] request to logout", ch->GetRemoteAddress().to_string());
                ch->Disconnect();
            }
            break;
            default: break;
        }
    }
}
