#pragma once

#include "actor/Package.h"

#include <system_error>

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;
    using std::string;
    using std::error_code;

    class GameWorld;
    class ServerModule;


    /***************************************************************************
     * Actor、流水线和处理器上下文共用的模块查询与发送接口。
     * Actor 发起发送时，流水线从末端查找处理器。上下文转发时从当前节点向前查找。
     * flag 由 EnvelopeFlag 组合而成，目标类型决定如何解释 target。
     **************************************************************************/
    class ACTOR_API ActorShellOutboundInvoker {

    public:
        ActorShellOutboundInvoker();
        virtual ~ActorShellOutboundInvoker();

        // 返回当前 Shell 所在的世界，生命周期由运行时管理。
        [[nodiscard]] virtual GameWorld *getWorld() const = 0;

        // 在所属世界中按注册名查找模块。返回借用指针，未注册时返回 nullptr。
        [[nodiscard]] virtual ServerModule *getModule(const string &name) const = 0;

        template<class T>
        requires std::derived_from<T, ServerModule>
        [[nodiscard]] T *getModuleT(const string &name) const;

        // 移交普通包的所有权。单向发送不创建会话，也不等待响应。
        virtual void sendPackage(int flag, int64_t target, PackageUnique &&pkg) = 0;

        // 用请求方分配的 sess 发起请求。返回值只报告同步路由错误。
        // 需要等待响应或超时时可使用 RemoteSession::remoteCall 管理会话。
        virtual error_code sendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) = 0;

        // 向原请求方发送响应。target 为请求方 ID，sess 必须与原请求一致。
        virtual void sendResponse(int flag, int64_t target, int64_t sess,PackageUnique &&pkg) = 0;
    };

    template<class T>
    requires std::derived_from<T, ServerModule>
    T *ActorShellOutboundInvoker::getModuleT(const string &name) const {
        if (auto *module = this->getModule(name); module != nullptr) {
            return dynamic_cast<T *>(module);
        }
        return nullptr;
    }
}
