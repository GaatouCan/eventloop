#include "runtime/gateway/ClientLoginHandler.h"
#include "runtime/gateway/Gateway.h"
#include "runtime/player/PlayerManager.h"
#include "runtime/login/LoginAuth.h"
#include "runtime/login/LoginProtocol.h"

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
        ctx->FireChannelActive();
    }

    void ClientLoginHandler::ChannelInactive(ChannelHandlerContext<Package> *ctx) {
        auto *ch = dynamic_cast<PlayerChannel *>(ctx->GetChannel());

        if (ch->HasAttribute(kChannelRepeatedKey) || ch->HasAttribute(kChannelLogoutKey))
            return;

        const auto pid_op = ch->Attribute(actor::kPlayerIDKey);
        if (!pid_op)
            return;

        const auto pid = pid_op.value();

        auto *gateway = GET_MODULE(ch, Gateway);
        const auto *plr_mgr = GET_MODULE(ch, PlayerManager);

        gateway->OnClientLogout(std::dynamic_pointer_cast<PlayerChannel>(ch->shared_from_this()));
        [[maybe_unused]] const auto ret = plr_mgr->TryRebindChannel(pid, nullptr);
    }

    awaitable<void> ClientLoginHandler::ChannelRead(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) {
        auto *ch = dynamic_cast<PlayerChannel *>(ctx->GetChannel());

        auto *auth = GET_MODULE(ch, LoginAuth);
        auto *gateway = GET_MODULE(ch, Gateway);
        auto *plr_mgr = GET_MODULE(ch, PlayerManager);

        if (const auto pid_op = ch->Attribute(actor::kPlayerIDKey)) {
            const auto pid = pid_op.value();

            if (pkg->GetID() == static_cast<int>(LoginProtocol::kLogoutRequest)) {
                ch->SetAttribute(kChannelLogoutKey, true);

                gateway->OnClientLogout(std::dynamic_pointer_cast<PlayerChannel>(ch->shared_from_this()));
                plr_mgr->RemovePlayer(pid);
                auth->OnLogoutRequest(std::dynamic_pointer_cast<PlayerChannel>(ch->shared_from_this()), std::move(pkg));

                co_return;
            }

            co_await ctx->FireChannelRead(std::move(pkg));
            co_return;
        }

        auth->OnLoginRequest(std::dynamic_pointer_cast<PlayerChannel>(ch->shared_from_this()), std::move(pkg));
    }
}
