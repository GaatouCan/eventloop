#pragma once

#include "runtime/runtime.export.h"

#include <actor/ServerModule.h>
#include <actor/player/PlayerChannel.h>

namespace uranus::runtime {

    using actor::GameWorld;
    using actor::ServerModule;
    using actor::player::PlayerChannel;
    using PackageUnique = actor::Package::PackageUnique;
    using std::shared_ptr;

    /***************************************************************************
     * 客户端登录流水线使用的认证模块。应用需注册具体实现，保留 LoginAuth 模块名，
     * 并实现 ServerModule 的启动和终止回调。请求由网关 I/O 线程分派，
     * 不同连接可能并发调用。异步处理时请复制连接的共享指针并移走请求包。
     **************************************************************************/
    class RUNTIME_API LoginAuth : public ServerModule {

    public:
        explicit LoginAuth(GameWorld *world);
        ~LoginAuth() override;

        GAMEWORLD_MODULE(LoginAuth)

        // 未绑定玩家 ID 的连接收到数据包时调用。校验协议和凭据，认证成功后通过
        // Gateway::onPlayerLogin 绑定玩家 ID，再由 PlayerManager::emplacePlayer 创建或换绑玩家。
        virtual void onLoginRequest(const shared_ptr<PlayerChannel> &ch, PackageUnique &&pkg) = 0;

        // 已登录客户端显式请求退出时调用。网关已解除连接绑定，玩家管理器已请求移除玩家。
        // 普通断线走连接解绑流程，不触发此回调。
        virtual void onLogoutRequest(const shared_ptr<PlayerChannel> &ch, PackageUnique &&pkg) = 0;
    };
}
