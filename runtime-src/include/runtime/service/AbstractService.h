#pragma once

#include "runtime/runtime.export.h"

#include <actor/player/PlayerID.h>
#include <actor/service/BaseService.h>


namespace uranus::runtime {

    using actor::ActorContext;
    using actor::service::BaseService;
    using actor::service::ServiceID;
    using actor::player::PlayerID;
    using PackageUnique = actor::Package::PackageUnique;

    /***************************************************************************
     * 业务服务可继承此类并通过 ServiceManager::registerService<T>(path) 注册。
     * 实现 name、onPackage 和 onRequest。下列发送方法均为单向发送，
     * 需要等待玩家或其他服务响应时使用 RemoteSession。
     **************************************************************************/
    class RUNTIME_API AbstractService : public BaseService {

    public:
        explicit AbstractService(ActorContext* ctx);
        ~AbstractService() override;

        // 从所属 ServiceShell 读取实例 ID，尚未绑定服务时返回 kInvalidServiceID。
        [[nodiscard]] ServiceID getServiceID() const;

        // 向其他服务的 Shell 投递消息。内置路由会忽略发给本服务实例的包。
        void sendToService(const ServiceID &sid, PackageUnique &&pkg) const;

        // 投递到玩家的 Shell，由玩家业务逻辑处理。
        void sendToPlayer(const PlayerID &pid, PackageUnique &&pkg) const;

        // 由网关按玩家 ID 查找连接并直接写入，跳过玩家的 onPackage。
        void sendToClient(const PlayerID &pid, PackageUnique &&pkg) const;
    };
}