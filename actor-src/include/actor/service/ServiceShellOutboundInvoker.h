#pragma once

#include "actor/ActorShellOutboundInvoker.h"

namespace uranus::actor::service {

    class ServiceShell;
    class BaseService;

    /***************************************************************************
     * 在通用发送接口上提供服务相关查询。处理器可从服务上下文取得 Shell 和业务实例，
     * 查询结果均为借用指针。
     **************************************************************************/
    class ACTOR_API ServiceShellOutboundInvoker : public virtual ActorShellOutboundInvoker {

    public:
        ServiceShellOutboundInvoker();
        ~ServiceShellOutboundInvoker() override;

        // 从流水线或上下文取得关联的服务 Shell。直接在 ServiceShell 上调用时当前实现返回 nullptr。
        [[nodiscard]] virtual ServiceShell *getServiceShell() const = 0;

        // 返回 Shell 绑定的服务实例，尚未绑定时返回 nullptr。
        [[nodiscard]] virtual BaseService *getService() const = 0;
    };
}
