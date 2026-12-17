#include "actor/async/AsyncResultInboundAdapter.h"
#include "actor/ActorShellHandlerContext.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    void AsyncResultInboundAdapter::handleEnvelope(ActorShellHandlerContext* ctx, Envelope&& evl) {
        auto* shell = dynamic_cast<AsyncActorShell*>(ctx->shell());
        if (shell == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kAsyncResult: {
                const auto oid = evl.extend;
                auto *op = shell->findAsyncOperate(oid);
                if (op == nullptr) {
                    // timeout 已移除操作，响应到达后回收保留的 ID。
                    shell->recycleOperateID(oid);
                    return;
                }

                const auto *data = std::get_if<unique_ptr<DataAsset>>(&evl.payload);
                if (data == nullptr)
                    return;

                auto *result = dynamic_cast<AsyncResult *>(data->get());
                if (result == nullptr)
                    return;

                if (const auto code = this->handleAsyncResult(ctx, op, result); code == ReturnCode::kRelease) {
                    shell->releaseAsyncOperate(oid);
                } else {
                    shell->discardAsyncOperate(oid);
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
