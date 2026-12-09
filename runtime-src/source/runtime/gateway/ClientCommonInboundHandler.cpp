#include "runtime/gateway/ClientCommonInboundHandler.h"
#include "runtime/player/PlayerManager.h"

#include <actor/GameWorld.h>
#include <actor/CodecErrorCode.h>
#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShell.h>
#include <network/ChannelHandlerContext.h>

#include <asio/error.hpp>
#include <spdlog/spdlog.h>


namespace uranus::runtime {

    using std::error_code;
    using std::exception_ptr;
    using network::ChannelHandlerMask;
    using actor::player::PlayerChannel;
    using actor::player::kPlayerIDKey;
    using actor::EnvelopeFlag;
    using actor::Envelope;

    int ClientCommonInboundHandler::getInboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kRead) |
               static_cast<int>(ChannelHandlerMask::kErrorCode) |
               static_cast<int>(ChannelHandlerMask::kException);
    }

    awaitable<void> ClientCommonInboundHandler::channelRead(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) {
        const auto *ch = dynamic_cast<PlayerChannel *>(ctx->channel());
        if (ch == nullptr) {
            co_await ctx->fireChannelRead(std::move(pkg));
            co_return;
        }

        const auto pid_op = ch->attr(kPlayerIDKey);
        if (!pid_op)
            co_return;

        const auto pid = pid_op.value();
        shared_ptr<PlayerShell> plr;

        if (!player_.expired()) {
            plr = player_.lock();
        } else {
            if (const auto *plr_mgr = GET_MODULE(ch, PlayerManager)) {
                plr = plr_mgr->findPlayer(pid);
                player_ = plr;
            }
        }

        if (plr != nullptr) {
            static constexpr auto kFlag = static_cast<int>(EnvelopeFlag::kFromClient) | static_cast<int>(EnvelopeFlag::kToPlayer);
            auto evl = Envelope::fromPackage(kFlag, pid, std::move(pkg));
            plr->pushEnvelope(std::move(evl));
        }
    }

    void ClientCommonInboundHandler::handleErrorCode(ChannelHandlerContext<Package> *ctx, error_code ec) {
        if (!ec || ec == asio::error::operation_aborted)
            return;

        if (ec.category() == actor::PackageCodecErrorCategory::category()) {
            SPDLOG_WARN("Channel[{:p}] codec error: {} ({})", static_cast<const void *>(ctx->channel()), ec.message(), ec.value());
            return;
        }

        if (ec == asio::error::eof
            || ec == asio::error::connection_reset
            || ec == asio::error::connection_aborted
            || ec == asio::error::broken_pipe
            || ec == asio::error::timed_out
            || ec == asio::error::not_connected
#ifdef URANUS_SSL
            || ec == asio::ssl::error::stream_truncated
#endif
        ) {
            SPDLOG_WARN("Channel[{:p}] codec error: {} ({})", static_cast<const void *>(ctx->channel()), ec.message(), ec.value());
            ctx->disconnect();
            return;
        }

        ctx->fireErrorCode(ec);
    }

    void ClientCommonInboundHandler::caughtException(ChannelHandlerContext<Package> *ctx, exception_ptr ex) noexcept {
        if (!ex)
            return;

        const auto *ch = ctx->channel();
        try {
            std::rethrow_exception(ex);
        } catch (const std::exception &e) {
            try {
                if (const auto pid = ch->attr(kPlayerIDKey); pid) {
                    SPDLOG_ERROR("Channel[player_id: {}] has exception: {}", static_cast<int64_t>(*pid), e.what());
                } else {
                    SPDLOG_ERROR("Channel[{}-{}] has exception: {}", ch->getRemoteAddress().to_string(), ch->getRemotePort(), e.what());
                }
            } catch (...) {
                SPDLOG_ERROR("Channel[{:p}] has exception: {}", static_cast<const void *>(ch), e.what());
            }
        } catch (...) {
            SPDLOG_ERROR("Channel[{:p}] has a non-standard exception", static_cast<const void *>(ch));
        }
    }
}
