#pragma once

#include "actor/ActorShellInboundInvoker.h"


namespace uranus::actor {
    class DataAsset;
}

namespace uranus::actor::service {

    /***************************************************************************
     * 服务流水线和处理器上下文的专用入站入口。
     * 初始化事件先于 Shell 激活事件，业务代码可在此读取启动参数。
     **************************************************************************/
    class ACTOR_API ServiceShellInboundInvoker : public virtual ActorShellInboundInvoker {

    public:
        ServiceShellInboundInvoker();
        ~ServiceShellInboundInvoker() override;

        // 向订阅 kInitial 的处理器传递借用的启动数据。未提供参数时 data 为空。
        virtual void fireServiceInitial(DataAsset *data) = 0;
    };
}
