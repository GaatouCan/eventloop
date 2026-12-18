#pragma once

#include "actor/BaseActor.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/service/ServiceID.h"

#include <common/AttributeKey.h>

namespace uranus::actor::service {

    ACTOR_API extern const common::AttributeKey<ServiceID> kServiceIDKey;

    /***************************************************************************
     * 绑定到 ServiceShell 的服务业务基类。继承 BaseActor 的包处理和请求回调，
     * 通过 get_executor() 可把协程调度到该服务的执行器。
     **************************************************************************/
    class ACTOR_API BaseService : public BaseActor {

    public:
        explicit BaseService(ActorContext *ctx);
        ~BaseService() override;

        // 返回 ServiceManager 按名称查找实例时使用的稳定名称。
        // 核心服务的实例名必须唯一。注册路径中的 core. 和 extend. 用于选择创建器。
        [[nodiscard]] virtual std::string name() const = 0;

        [[nodiscard]] async::AsyncActorShell::ExecutorAdapter get_executor() const noexcept;
    };
}
