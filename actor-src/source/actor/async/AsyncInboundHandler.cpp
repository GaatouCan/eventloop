#include "actor/async/AsyncInboundHandler.h"
#include "actor/ActorShellHandlerContext.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/async/TickTimer.h"
#include "actor/async/RemoteSession.h"

namespace uranus::actor::async {
    void AsyncInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *shell = dynamic_cast<AsyncActorShell *>(ctx->shell());
        if (shell == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kResponse: {
                const auto oid = evl.extend;
                auto *op = shell->findAsyncOperate(oid);
                if (op == nullptr) {
                    shell->recycleOperateID(oid);
                    return;
                }

                auto *sess = dynamic_cast<detail::BaseRemoteCallOperate *>(op);
                if (sess == nullptr)
                    return;

                if (auto *res = std::get_if<PackageUnique>(&evl.payload)) {
                    std::invoke(*sess, std::move(*res), std::error_code{});
                }
            }
            break;
            case EnvelopeType::kTimeout: {
                const auto oid = evl.extend;
                if (auto *op = shell->findAsyncOperate(oid); op != nullptr) {
                    if (auto *timeout = dynamic_cast<detail::BaseAsyncWaitOperate *>(op)) {
                        if (auto *tick = std::get_if<uint32_t>(&evl.payload)) {
                            std::invoke(*timeout, *tick, std::error_code{});
                            shell->releaseAsyncOperate(oid);
                        }
                    } else if (auto *sess = dynamic_cast<detail::BaseRemoteCallOperate *>(op)) {
                        std::invoke(*sess, nullptr, AsyncErrorCode::kTimeout);
                        shell->discardAsyncOperate(oid);
                    }
                    // TODO: else if other async operate
                }
            }
            break;
            default: {
                ctx->fireEnvelope(std::move(evl));
            }
            break;
        }
    }
}
