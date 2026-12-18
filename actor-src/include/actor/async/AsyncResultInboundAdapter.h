#pragma once

#include "actor/ActorShellInboundAdapter.h"


namespace uranus::actor::async {

    class AsyncOperate;
    class AsyncResult;

    /***************************************************************************
     * 处理业务自定义的 kAsyncResult 信封。实现 handleAsyncResult 并在工厂注册，
     * 把处理器加入目标 Shell 的 YAML 流水线。服务中应排在 service.inbound.common 前。
     * 内置 actor.inbound.async 负责请求响应和超时，其他信封会继续向后传递。
     **************************************************************************/
    class ACTOR_API AsyncResultInboundAdapter : public ActorShellInboundAdapter {

    public:
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) final;

    protected:
        enum class ReturnCode {
            kRelease,
            kDiscard,
        };

        // 按信封中的操作 ID 找到 op 后调用。op 和 res 均为借用指针，不可留到回调结束后使用。
        // 返回 ReturnCode::kRelease 释放操作和 ID。若仍有超时信封在途，
        // 返回 ReturnCode::kDiscard 保留 ID 至超时信封到达。适配器负责移除操作。
        virtual ReturnCode handleAsyncResult(ActorShellHandlerContext *ctx, AsyncOperate *op, AsyncResult *res) const = 0;
    };
}
