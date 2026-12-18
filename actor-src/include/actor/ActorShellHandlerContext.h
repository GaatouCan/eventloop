#pragma once

#include "actor/actor.export.h"

#include "actor/ActorShellHandler.h"
#include "actor/ActorShellInboundInvoker.h"
#include "actor/ActorShellOutboundInvoker.h"

#include <pipeline/PipelineHandlerContext.h>


namespace uranus::actor {

    using pipeline::PipelineHandlerContext;

    class AbstractActorShell;

    /***************************************************************************
     * 标识流水线中的当前处理器及其位置。入站用 fire 方法向后传递，
     * 出站用 send 方法向前传递。直接从流水线重新发起同一事件可能再次进入当前处理器。
     **************************************************************************/
    class ACTOR_API ActorShellHandlerContext : public virtual PipelineHandlerContext<ActorShellHandler>,
                                               public virtual ActorShellInboundInvoker,
                                               public virtual ActorShellOutboundInvoker {
    public:
        ActorShellHandlerContext();
        ~ActorShellHandlerContext() override;

        // 借用当前流水线所属的 Shell，可用它访问 Actor 或将任务排到该 Shell 的队列。
        [[nodiscard]] virtual AbstractActorShell *shell() const = 0;
    };
}
