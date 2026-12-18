#pragma once

#include "runtime/runtime.export.h"

#include <actor/player/BasePlayer.h>
#include <actor/service/ServiceID.h>

namespace uranus::runtime {

    using actor::ActorContext;
    using actor::player::BasePlayer;
    using actor::player::PlayerID;
    using actor::service::ServiceID;
    using PackageUnique = actor::Package::PackageUnique;


    /***************************************************************************
     * 业务玩家可继承此类并通过 PlayerManager::registerPlayer<T>() 注册。
     * 实现 onPackage、onRequest 和 onReconnect。默认换绑流程不会自动调用 onReconnect。
     * 下列发送方法均移交包的所有权，需要请求响应时使用 RemoteSession。
     **************************************************************************/
    class RUNTIME_API AbstractPlayer : public BasePlayer {

    public:
        explicit AbstractPlayer(ActorContext *ctx);
        ~AbstractPlayer() override;

        // 从所属 PlayerShell 读取 ID，尚未绑定玩家时返回 kInvalidPlayerID。
        [[nodiscard]] PlayerID getPlayerID() const;

        // 向指定服务投递单向消息，由目标服务的 onPackage 接收。
        void sendToService(const ServiceID &sid, PackageUnique &&pkg) const;

        // 写入本玩家当前绑定的连接。没有可用连接时，内置出站处理器会丢弃该包。
        void sendToClient(PackageUnique &&pkg) const;
    };
}
