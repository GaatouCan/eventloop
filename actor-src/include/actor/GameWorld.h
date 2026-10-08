#pragma once

#include "Envelope.h"
#include "ServerModule.h"

#include <eventloop/EventLoop.h>


namespace uranus::actor {

    using eventloop::EventLoop;
    using std::string;
    using std::unique_ptr;
    using std::make_unique;


    class ACTOR_API GameWorld : public virtual EventLoop<Envelope> {

    public:
        GameWorld();
        ~GameWorld() override;

        DISABLE_COPY_MOVE(GameWorld)

        [[nodiscard]] const char *GetEventLoopName() const noexcept override {
            return "GameWorld";
        }

        virtual void RegisterModule(unique_ptr<ServerModule> &&module) = 0;

        template<class T, class... Args>
        requires std::derived_from<T, ServerModule>
        void RegisterModuleT(Args &&... args);

        [[nodiscard]] virtual ServerModule *GetModule(const string &name) const = 0;
    };

    template<class T, class ... Args>
    requires std::derived_from<T, ServerModule>
    void GameWorld::RegisterModuleT(Args &&...args) {
        auto module = make_unique<T>(this, std::forward<Args>(args)...);
        this->RegisterModule(std::move(module));
    }
}

#define GET_MODULE(inst, name) \
    (inst)->GetModuleT<name>(#name)
