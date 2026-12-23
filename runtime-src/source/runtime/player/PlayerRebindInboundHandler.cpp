#include "runtime/player/PlayerRebindInboundHandler.h"
#include "runtime/player/PlayerManager.h"

#include <actor/GameWorld.h>
#include <actor/player/PlayerShell.h>
#include <actor/player/PlayerShellHandlerContext.h>


namespace uranus::runtime {

    using asio::co_spawn;
    using asio::awaitable;
    using actor::player::PlayerShellHandlerMask;
    using actor::player::kInvalidPlayerID;

    int PlayerRebindInboundHandler::getInboundMask() const {
        return static_cast<int>(PlayerShellHandlerMask::kRebind);
    }

    void PlayerRebindInboundHandler::channelRebind(
        PlayerShellHandlerContext *ctx,
        const shared_ptr<PlayerChannel> &ch
    ) {
        auto *shell = ctx->getPlayerShell();

        const auto pid = shell->getPlayerID();
        if (pid == kInvalidPlayerID)
            return;

        if (timer_ != nullptr) {
            timer_->cancel();
            timer_.reset();
        }

        if (ch != nullptr)
            return;

        auto *mgr = GET_MODULE(shell, PlayerManager);
        timer_ = make_unique<default_token::as_default_on_t<TickTimer<>>>(shell);
        co_spawn(shell->get_executor(), [this, mgr, pid] -> awaitable<void> {
            const auto [ec, tick] = co_await timer_->asyncWait(5 * 100);
            if (ec) {
                co_return;
            }
            mgr->removePlayer(pid);
        }, shell->detached());
    }

    void PlayerRebindInboundHandler::handleEnvelope(
        ActorShellHandlerContext *ctx,
        Envelope &&evl
    ) {

    }
}
