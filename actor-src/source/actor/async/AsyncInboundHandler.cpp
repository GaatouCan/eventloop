#include "actor/async/AsyncInboundHandler.h"
#include "actor/ActorShellHandlerContext.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/RemoteSession.h"
#include "actor/async/TickTimer.h"

namespace uranus::actor::async {
    void AsyncInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *shell = dynamic_cast<AsyncActorShell *>(ctx->shell());
        if (shell == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kTimeout: {
                const auto oid = evl.extend;
                auto *op = shell->findAsyncOperate(oid);
                if (op == nullptr) {
                    // 响应已移除操作，timeout 到达后回收保留的 ID。
                    shell->recycleOperateID(oid);
                    return;
                }

                if (auto *timeout = dynamic_cast<detail::BaseAsyncWaitOperate *>(op)) {
                    std::invoke(*timeout, error_code{}, static_cast<uint32_t>(evl.source));
                    shell->releaseAsyncOperate(oid);
                } else if (auto *sess = dynamic_cast<detail::BaseRemoteCallOperate *>(op)) {
                    // timeout 先到，只释放操作；ID 保留到迟到响应被消费后再回收。
                    std::invoke(*sess, AsyncErrorCode::kTimeout, nullptr);
                    shell->discardAsyncOperate(oid);
                } else {
                    // 可能其它操作超时了 先弃用id
                    op->cancel(AsyncErrorCode::kTimeout);
                    shell->discardAsyncOperate(oid);
                }
            }
            break;
            case EnvelopeType::kResponse: {
                const auto oid = evl.extend;
                auto *op = shell->findAsyncOperate(oid);
                if (op == nullptr) {
                    // timeout 已移除操作，响应到达后回收保留的 ID。
                    shell->recycleOperateID(oid);
                    return;
                }

                auto *sess = dynamic_cast<detail::BaseRemoteCallOperate *>(op);
                if (sess == nullptr) {
                    shell->discardAsyncOperate(oid);
                    return;
                }

                if (auto *res = std::get_if<PackageUnique>(&evl.payload)) {
                    // 已取消的操作由 dispatch 阻止重复回调；响应消费后统一等待 timeout 回收 ID。
                    std::invoke(*sess, error_code{}, std::move(*res));
                    shell->discardAsyncOperate(oid);
                }
            }
            break;
            // case EnvelopeType::kAsyncResult: {
            //     const auto oid = evl.extend;
            //
            //     auto *op = shell->findAsyncOperate(oid);
            //     if (op == nullptr) {
            //         // timeout 已移除操作，响应到达后回收保留的 ID。
            //         shell->recycleOperateID(oid);
            //         return;
            //     }
            //
            //     if (const auto *data = std::get_if<unique_ptr<DataAsset>>(&evl.payload)) {
            //         if (auto *result = dynamic_cast<AsyncResult *>(data->get())) {
            //             const auto res = this->handleAsyncResult(shell, oid, op, result);
            //         }
            //     }
            //
            //     shell->discardAsyncOperate(oid);
            // }
            // break;
            default: {
                ctx->fireEnvelope(std::move(evl));
            }
            break;
        }
    }
}
