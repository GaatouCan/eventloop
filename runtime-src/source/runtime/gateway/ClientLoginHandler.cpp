#include "runtime/gateway/ClientLoginHandler.h"
#include "runtime/gateway/Gateway.h"
#include "runtime/login/LoginAuth.h"
#include "runtime/login/LoginProtocol.h"
#include "runtime/player/PlayerManager.h"

#include <actor/GameWorld.h>
#include <actor/player/PlayerChannel.h>
#include <network/ChannelHandlerContext.h>

namespace uranus::runtime {

    using network::ChannelHandlerMask;
    using actor::player::PlayerChannel;
    using actor::player::kPlayerIDKey;
    using actor::GameWorld;

    int ClientLoginHandler::getInboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kActive) |
               static_cast<int>(ChannelHandlerMask::kInactive) |
               static_cast<int>(ChannelHandlerMask::kRead);
    }

    void ClientLoginHandler::channelActive(ChannelHandlerContext<Package> *ctx) {
        ctx->fireChannelActive();
    }

    void ClientLoginHandler::channelInactive(ChannelHandlerContext<Package> *ctx) {
        auto *ch = dynamic_cast<PlayerChannel *>(ctx->channel());

        if (ch->hasAttr(kChannelRepeatedKey) || ch->hasAttr(kChannelLogoutKey))
            return;

        const auto pid_op = ch->attr(kPlayerIDKey);
        if (!pid_op)
            return;

        const auto pid = pid_op.value();

        auto *gateway = GET_MODULE(ch, Gateway);
        const auto *plr_mgr = GET_MODULE(ch, PlayerManager);

        gateway->onClientLogout(std::dynamic_pointer_cast<PlayerChannel>(ch->shared_from_this()));
        [[maybe_unused]] const auto ret = plr_mgr->tryRebindChannel(pid, nullptr);
    }

    awaitable<void> ClientLoginHandler::channelRead(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) {
        auto *ch = dynamic_cast<PlayerChannel *>(ctx->channel());

        auto *auth = GET_MODULE(ch, LoginAuth);
        auto *gateway = GET_MODULE(ch, Gateway);
        auto *plr_mgr = GET_MODULE(ch, PlayerManager);

        if (const auto pid_op = ch->attr(kPlayerIDKey)) {
            const auto pid = pid_op.value();

            if (pkg->getID() == static_cast<int>(LoginProtocol::kLogoutRequest)) {
                ch->setAttr(kChannelLogoutKey, true);

                gateway->onClientLogout(std::dynamic_pointer_cast<PlayerChannel>(ch->shared_from_this()));
                plr_mgr->removePlayer(pid);
                auth->onLogoutRequest(std::dynamic_pointer_cast<PlayerChannel>(ch->shared_from_this()), std::move(pkg));

                co_return;
            }

            co_await ctx->fireChannelRead(std::move(pkg));
            co_return;
        }

        auth->onLoginRequest(std::dynamic_pointer_cast<PlayerChannel>(ch->shared_from_this()), std::move(pkg));
    }
}
