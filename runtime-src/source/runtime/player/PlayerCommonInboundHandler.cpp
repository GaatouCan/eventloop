#include "runtime/player/PlayerCommonInboundHandler.h"
#include "runtime/player/PlayerManager.h"

#include <actor/GameWorld.h>
#include <actor/player/PlayerShell.h>
#include <actor/player/PlayerShellHandlerContext.h>

#include <asio/co_spawn.hpp>
#include <asio/detached.hpp>
#include <asio/use_awaitable.hpp>
#include <spdlog/spdlog.h>


namespace uranus::runtime {

    using std::error_code;
    using std::exception_ptr;
    using asio::co_spawn;
    using asio::detached;
    using asio::awaitable;
    using asio::use_awaitable;
    using actor::player::PlayerShell;
    using actor::player::BasePlayer;
    using actor::player::kInvalidPlayerID;
    using actor::player::PlayerShellHandlerMask;
    using actor::EnvelopeType;
    using actor::EnvelopeFlag;
    using actor::async::TickTimer;
    using PackageUnique = actor::Package::PackageUnique;


    PlayerCommonInboundHandler::PlayerCommonInboundHandler()= default;
    PlayerCommonInboundHandler::~PlayerCommonInboundHandler() = default;

    int PlayerCommonInboundHandler::getInboundMask() const {
        return static_cast<int>(PlayerShellHandlerMask::kInitial) |
               static_cast<int>(PlayerShellHandlerMask::kActive) |
               static_cast<int>(PlayerShellHandlerMask::kInactive) |
               static_cast<int>(PlayerShellHandlerMask::kRebind) |
               static_cast<int>(PlayerShellHandlerMask::kReceived) |
               static_cast<int>(PlayerShellHandlerMask::kErrorCode) |
               static_cast<int>(PlayerShellHandlerMask::kException);
    }

    void PlayerCommonInboundHandler::playerInitial(
        PlayerShellHandlerContext *ctx,
        const shared_ptr<PlayerChannel> &ch,
        DataAsset *data
    ) {
        if (auto *plr = ctx->getPlayer(); plr != nullptr) {
            plr->onInitial(data);
        }
    }

    void PlayerCommonInboundHandler::actorShellActive(ActorShellHandlerContext *ctx) {
        if (auto *plr = dynamic_cast<PlayerShellHandlerContext *>(ctx)->getPlayer(); plr != nullptr) {
            plr->onStart();
        }
    }

    void PlayerCommonInboundHandler::actorShellInactive(ActorShellHandlerContext *ctx) {
        if (auto *plr = dynamic_cast<PlayerShellHandlerContext *>(ctx)->getPlayer(); plr != nullptr) {
            plr->onTerminate();
        }
    }

    void PlayerCommonInboundHandler::channelRebind(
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
        }, detached);
    }

    void PlayerCommonInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *plr = dynamic_cast<PlayerShellHandlerContext *>(ctx)->getPlayer();
        if (plr == nullptr)
            return;

        auto *shell = dynamic_cast<PlayerShellHandlerContext *>(ctx)->getPlayerShell();
        if (shell == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kPackage: {
                if (const auto *pkg = std::get_if<PackageUnique>(&evl.payload)) {
                    plr->onPackage(evl.flag, evl.source, pkg->get());
                }
            }
            break;
            case EnvelopeType::kRequest: {
                if (const auto *pkg = std::get_if<PackageUnique>(&evl.payload)) {
                    static constexpr auto kFlag = static_cast<int>(EnvelopeFlag::kToService);
                    const auto from = evl.source;
                    const auto sess = evl.extend;

                    auto res = plr->onRequest(evl.flag, evl.source, pkg->get());
                    shell->sendResponse(kFlag, from, sess, std::move(res));
                }
            }
            break;
            default: {
                ctx->fireEnvelope(std::move(evl));
            }
            break;
        }
    }

    void PlayerCommonInboundHandler::handleErrorCode(ActorShellHandlerContext *ctx, error_code ec) {
    }

    void PlayerCommonInboundHandler::caughtException(ActorShellHandlerContext *ctx, exception_ptr ex) noexcept {
        if (!ex)
            return;

        const auto *shell = dynamic_cast<PlayerShellHandlerContext *>(ctx)->getPlayerShell();
        const auto pid = shell->getPlayerID();

        try {
            std::rethrow_exception(ex);
        } catch (const std::exception &e) {
            if (pid != kInvalidPlayerID) {
                SPDLOG_CRITICAL("PlayerShell[{}] has caught exception: {}", pid, e.what());
            } else {
                SPDLOG_CRITICAL("PlayerShell[{:p}] has caught exception: {}", static_cast<const void *>(shell), e.what());
            }
        } catch (...) {
            if (pid != kInvalidPlayerID) {
                SPDLOG_CRITICAL("PlayerShell[{}] has caught a non-standard exception", pid);
            } else {
                SPDLOG_CRITICAL("PlayerShell[{:p}] has caught a non-standard exception", static_cast<const void *>(shell));
            }
        }
    }
}
