#pragma once

#include "actor/ActorShellInboundInvoker.h"


namespace uranus::actor {
    class DataAsset;
}

namespace uranus::actor::player {

    class PlayerChannel;

    using std::shared_ptr;

    /***************************************************************************
     * 玩家流水线和处理器上下文的专用入站入口。
     * 区分首次创建玩家与已有玩家更换连接，后者保留原有的玩家实例。
     **************************************************************************/
    class ACTOR_API PlayerShellInboundInvoker : public virtual ActorShellInboundInvoker {

    public:
        PlayerShellInboundInvoker();
        ~PlayerShellInboundInvoker() override;

        // 向订阅 kInitial 的处理器传递初始连接和可空的初始化数据。
        virtual void firePlayerInitial(const shared_ptr<PlayerChannel> &ch, DataAsset *data) = 0;

        // 向订阅 kRebind 的处理器传递更新后的连接，空指针表示已解绑。
        virtual void fireChannelRebind(const shared_ptr<PlayerChannel> &ch) = 0;
    };
}
