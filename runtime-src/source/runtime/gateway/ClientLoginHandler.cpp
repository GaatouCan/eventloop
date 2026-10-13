#include "runtime/gateway/ClientLoginHandler.h"
#include "runtime/gateway/Gateway.h"
#include "runtime/player/PlayerManager.h"

#include <actor/player/PlayerChannel.h>
#include <actor/GameWorld.h>
#include <network/ChannelHandlerContext.h>

namespace uranus::runtime {

    using network::ChannelHandlerMask;
    using actor::PlayerChannel;
    using actor::GameWorld;

    int ClientLoginHandler::GetInboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kActive) |
               static_cast<int>(ChannelHandlerMask::kInactive) |
               static_cast<int>(ChannelHandlerMask::kRead);
    }

    void ClientLoginHandler::ChannelActive(ChannelHandlerContext<Package> *ctx) {
        // TODO
        ctx->FireChannelActive();
    }

    void ClientLoginHandler::ChannelInactive(ChannelHandlerContext<Package> *ctx) {
        auto *ch = dynamic_cast<PlayerChannel *>(ctx->GetChannel());

    }

    awaitable<void> ClientLoginHandler::ChannelRead(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) {
        const auto *ch = dynamic_cast<PlayerChannel *>(ctx->GetChannel());

        auto *gateway = GET_MODULE(ch, Gateway);
        auto *plr_mgr = GET_MODULE(ch, PlayerManager);

        const auto pid_op = ch->Attribute(actor::kPlayerIDKey);
        if (pid_op.has_value()) {
            // TODO: handle logout request
            co_await ctx->FireChannelRead(std::move(pkg));
            co_return;
        }

        // TODO: handle login request
    }
}
