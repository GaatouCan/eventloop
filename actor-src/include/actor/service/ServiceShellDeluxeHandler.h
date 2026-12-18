#pragma once

#include "actor/service/ServiceShellInboundHandler.h"
#include "actor/service/ServiceShellOutboundHandler.h"

namespace uranus::actor::service {

    /***************************************************************************
     * 需要在同一实例中处理服务入站与出站事件时使用。
     * 两个方向的掩码默认均为零，分别重写 getInboundMask() 和 getOutboundMask()
     * 选择事件。入站从前向后传递，出站从后向前传递。
     **************************************************************************/
    class ACTOR_API ServiceShellDeluxeHandler : public virtual ServiceShellInboundHandler, public virtual ServiceShellOutboundHandler {

    public:
        ServiceShellDeluxeHandler();
        ~ServiceShellDeluxeHandler() override;
    };
}
