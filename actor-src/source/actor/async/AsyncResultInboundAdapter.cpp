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
                    // 超时先到时操作已被移除，迟到的异步结果只负责回收保留的 ID。
                    shell->recycleOperateID(oid);
                    return;
                }

                const auto *data = std::get_if<unique_ptr<DataAsset>>(&evl.payload);
                if (data == nullptr)
                    return;

                auto *result = dynamic_cast<AsyncResult *>(data->get());
                if (result == nullptr)
                    return;

                switch (this->handleAsyncResult(ctx, op, result)) {
                    case ReturnCode::kRelease: {
                        shell->releaseAsyncOperate(oid);
                    }
                    break;
                    case ReturnCode::kDiscard: {
                        shell->discardAsyncOperate(oid);
                    }
                    break;
                    case ReturnCode::kFire: {
                        ctx->fireEnvelope(std::move(evl));
                    }
                    break;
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
