#pragma once

#include "actor/ActorShellHandler.h"
#include "actor/Envelope.h"

#include <exception>
#include <system_error>

namespace uranus::actor {

    using std::error_code;
    using std::exception_ptr;

    class ActorShellHandlerContext;

    /**
     * 玩家和服务共用的入站处理器。重写 getInboundMask()，将所需的
     * ActorShellHandlerMask 枚举值转为 int 后按位或。掩码为零时不会收到事件。
     * 流水线按安装顺序查找匹配节点。要继续传播事件，请调用 ctx 上对应的 fire 方法。
     **/
    class ACTOR_API ActorShellInboundHandler : public virtual ActorShellHandler {

    public:
        ActorShellInboundHandler();
        ~ActorShellInboundHandler() override;

        [[nodiscard]] int getOutboundMask() const override { return 0; }

        // Shell 启动时同步触发。此时事件循环可能尚未运行，需在所属执行器上执行的工作可排队提交。
        virtual void actorShellActive(ActorShellHandlerContext *ctx) = 0;

        // Shell 清理队列后触发。此时应释放资源，不能依赖再次投递到该 Shell 的任务。
        virtual void actorShellInactive(ActorShellHandlerContext *ctx) = 0;

        // 按 evl.type 分派队列中的消息。对未消费的消息调用 ctx->fireEnvelope(std::move(evl))，
        // 让后续处理器有机会处理任务、响应和超时。
        virtual void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) = 0;

        virtual void handleDispose(ActorShellHandlerContext *ctx, Envelope &&evl) = 0;

        virtual void handleBeginProcess(ActorShellHandlerContext *ctx) = 0;

        virtual void handleAfterProcess(ActorShellHandlerContext *ctx) = 0;

        // 处理流水线报告的错误码。需要继续传播时调用 ctx->fireErrorCode(ec)。
        virtual void handleErrorCode(ActorShellHandlerContext *ctx, error_code ec) = 0;

        // 处理流水线捕获的异常。ex 可能为空，重新抛出以检查类型时须在此函数内捕获。
        virtual void caughtException(ActorShellHandlerContext *ctx, exception_ptr ex) noexcept = 0;
    };
}
