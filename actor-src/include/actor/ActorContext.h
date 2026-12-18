#pragma once

#include "actor/ActorShellOutboundInvoker.h"

#include <common/AttributeMap.h>
#include <common/noncopy.h>


namespace uranus::actor {

    using common::AttributeMap;

    /***************************************************************************
     * 业务对象通过 BaseActor::getContext() 借用此接口。实际上下文由所属 Shell 提供，
     * 可读写属性、查找世界模块，并通过出站流水线发送消息。
     **************************************************************************/
    class ACTOR_API ActorContext : public virtual AttributeMap, public virtual ActorShellOutboundInvoker {

    public:
        ActorContext();
        ~ActorContext() override;

        DISABLE_COPY_MOVE(ActorContext)
    };
}
