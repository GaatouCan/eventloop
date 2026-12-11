#pragma once

#include "actor/Envelope.h"
#include "actor/ServerModule.h"

#include <eventloop/EventLoop.h>


namespace uranus::actor {

    using std::unique_ptr;
    using std::make_unique;
    using std::string;
    using eventloop::EventLoop;


    class ACTOR_API GameWorld : public virtual EventLoop<Envelope> {

    public:
        GameWorld();
        ~GameWorld() override;

        DISABLE_COPY_MOVE(GameWorld)

        virtual void registerModule(unique_ptr<ServerModule> &&module) = 0;

        template<class T, class... Args>
        requires std::derived_from<T, ServerModule>
        void registerModule(Args&&... args);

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
