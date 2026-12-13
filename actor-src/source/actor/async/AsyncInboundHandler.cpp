#include "actor/async/AsyncInboundHandler.h"
#include "actor/async/AsyncErrorCode.h"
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
                    // timeout 已移除操作，响应到达后回收保留的 ID。
                    shell->recycleOperateID(oid);
                    return;
                }

                auto *sess = dynamic_cast<detail::BaseRemoteCallOperate *>(op);
                if (sess == nullptr)
                    return;

                if (auto *res = std::get_if<PackageUnique>(&evl.payload)) {
                    // 已取消的操作由 dispatch 阻止重复回调；响应消费后统一等待 timeout 回收 ID。
                    std::invoke(*sess, error_code{}, std::move(*res));
                    shell->discardAsyncOperate(oid);
                }
            }
            break;
            case EnvelopeType::kTimeout: {
                const auto oid = evl.extend;
                auto *op = shell->findAsyncOperate(oid);
                if (op == nullptr) {
                    // 响应已移除操作，timeout 到达后回收保留的 ID。
                    shell->recycleOperateID(oid);
                    return;
                }

                if (auto *timeout = dynamic_cast<detail::BaseAsyncWaitOperate *>(op)) {
                    if (auto *tick = std::get_if<uint32_t>(&evl.payload)) {
                        std::invoke(*timeout, error_code{}, *tick);
                        shell->releaseAsyncOperate(oid);
                    }
                } else if (auto *sess = dynamic_cast<detail::BaseRemoteCallOperate *>(op)) {
                    // timeout 先到，只释放操作；ID 保留到迟到响应被消费后再回收。
                    std::invoke(*sess, AsyncErrorCode::kTimeout, nullptr);
                    shell->discardAsyncOperate(oid);
                }
                // TODO: else if other async operate
            }
            break;
            case EnvelopeType::kAsyncResponse: {
                const auto oid = evl.source;
                if (auto *response = std::get_if<unique_ptr<DataAsset>>(&evl.payload)) {
                    // TODO:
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
