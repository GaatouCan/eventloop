#pragma once

#include "actor/ActorShellInboundAdapter.h"


namespace uranus::actor::async {

    class AsyncOperate;
    class AsyncResult;

    /**
     * 处理业务自定义的 kAsyncResult 信封。可按业务类型分别实现 handleAsyncResult，
     * 在工厂注册各处理器后，按分发顺序加入目标 Shell 的 YAML 流水线。
     * player.inbound.package 和 service.inbound.package 都会转发 kAsyncResult。
     * 请求响应和超时由内置的 actor.inbound.async 处理。
     *
     * 每个处理器只消费自己负责的结果，其余结果返回 kFire 继续传递。
     * 若结果传到链尾仍无人消费，信封会被销毁，操作和 ID 不会随信封自动释放。
     **/
    class ACTOR_API AsyncResultInboundAdapter : public ActorShellInboundAdapter {

    public:
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) final;

    protected:
        enum class ReturnCode {
            // 已消费结果，没有后续信封，释放操作和 ID。
            kRelease,
            // 已消费结果，仍有超时信封在途，释放操作并保留 ID，待超时信封到达后回收。
            kDiscard,
            // 未消费结果，保留操作和 ID，将原信封传给下一个订阅 kReceived 的处理器。
            kFire,
        };

        // op 和 res 均为借用指针，仅在本次回调中有效。适配器根据返回值清理操作或转发信封。
        // 返回 kFire 时须保持操作和结果原样，不要完成或取消操作，也不要移走结果中的数据。
        virtual ReturnCode handleAsyncResult(ActorShellHandlerContext *ctx, AsyncOperate *op, AsyncResult *res) const = 0;
    };
}
