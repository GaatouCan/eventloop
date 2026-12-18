#pragma once

#include "actor/ActorShellHandler.h"
#include "actor/ActorShellInboundInvoker.h"
#include "actor/ActorShellOutboundInvoker.h"

#include <pipeline/Pipeline.h>


namespace uranus::actor {

    using pipeline::Pipeline;

    class AbstractActorShell;

    /***************************************************************************
     * 一个 Shell 的处理器链。入站事件从首个匹配节点开始，出站发送从末个匹配节点开始。
     * 处理器内部要延续当前遍历时，使用传入的 ActorShellHandlerContext。
     **************************************************************************/
    class ACTOR_API ActorShellPipeline : public virtual Pipeline<ActorShellHandler>,
                                         public virtual ActorShellInboundInvoker,
                                         public virtual ActorShellOutboundInvoker {
    public:
        ActorShellPipeline();
        ~ActorShellPipeline() override;

        // 返回拥有此流水线的 Shell。流水线不接管 Shell 的生命周期。
        [[nodiscard]] virtual AbstractActorShell *shell() const = 0;
    };
}
