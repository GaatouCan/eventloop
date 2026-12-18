#pragma once

#include "actor/ActorShellHandler.h"
#include "actor/Package.h"

#include <system_error>

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;
    using std::error_code;

    class ActorShellHandlerContext;

    /***************************************************************************
     * 玩家和服务共用的出站处理器。重写 getOutboundMask()，按需组合
     * kSendPackage、kSendRequest 和 kSendResponse。掩码为零时不会收到发送事件。
     * 出站按安装顺序反向遍历。转发时调用 ctx 的同名方法，从当前节点向前查找，
     * 直接调用 Shell 的发送方法会从流水线末端重新开始。
     **************************************************************************/
    class ACTOR_API ActorShellOutboundHandler : public virtual ActorShellHandler {

    public:
        ActorShellOutboundHandler();
        ~ActorShellOutboundHandler() override;

        [[nodiscard]] int getInboundMask() const override { return 0; }

        // 发送无需响应的包。根据 flag 中的 EnvelopeFlag 解释目标 ID，转发时移动 pkg。
        virtual void sendPackage(ActorShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) = 0;

        // 发送带会话 ID 的请求。转发时保留 sess，并原样返回 ctx->sendRequest 的错误码。
        // 路由失败应立即返回错误，成功只表示已尝试投递，响应仍可能超时。
        virtual error_code sendRequest(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique&& pkg) = 0;

        // 将响应发回原请求方。target 取请求的 source，sess 沿用请求的 extend，
        // 以便请求方找到对应的待完成操作。
        virtual void sendResponse(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique&& pkg) = 0;
    };
}
