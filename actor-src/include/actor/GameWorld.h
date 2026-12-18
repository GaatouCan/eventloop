#pragma once

#include "actor/Envelope.h"
#include "actor/ServerModule.h"

#include <eventloop/EventLoop.h>


namespace uranus::actor {

    using std::unique_ptr;
    using std::make_unique;
    using std::string;
    using eventloop::EventLoop;


    /***************************************************************************
     * 以 Envelope 为任务类型的事件循环，同时提供模块注册和查询。
     * 应用在启动回调中注册模块，Actor 通过所属世界访问同一组模块。
     **************************************************************************/
    class ACTOR_API GameWorld : public virtual EventLoop<Envelope> {

    public:
        GameWorld();
        ~GameWorld() override;

        DISABLE_COPY_MOVE(GameWorld)

        // 接管模块所有权。GameWorldEngine 按模块名称去重，同名时保留先注册的实例。
        virtual void registerModule(unique_ptr<ServerModule> &&module) = 0;

        template<class T, class... Args>
        requires std::derived_from<T, ServerModule>
        void registerModule(Args&&... args);

        // 按 ServerModule::name() 查找模块，未注册时返回 nullptr。调用方借用返回的实例。
        [[nodiscard]] virtual ServerModule *getModule(const string &name) const = 0;

        template<class T>
        requires std::derived_from<T, ServerModule>
        [[nodiscard]] T *getModuleT(const string &name) const;
    };

    template<class T, class... Args>
    requires std::derived_from<T, ServerModule>
    void GameWorld::registerModule(Args &&...args) {
        auto module = make_unique<T>(this, std::forward<Args>(args)...);
        this->registerModule(std::move(module));
    }

    template<class T>
    requires std::derived_from<T, ServerModule>
    T *GameWorld::getModuleT(const string &name) const {
        auto *res = this->getModule(name);
        return res != nullptr ? dynamic_cast<T *>(res) : nullptr;
    }
}

#define GET_MODULE(inst, name) (inst)->getModuleT<name>(#name)
