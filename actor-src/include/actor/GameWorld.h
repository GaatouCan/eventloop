#pragma once

#include "ServerModule.h"

#include <memory>
#include <asio/any_io_executor.hpp>
#include <asio/strand.hpp>


namespace uranus::actor {

    using std::unique_ptr;
    using std::make_unique;
    using std::string;
    using asio::any_io_executor;
    using asio::strand;


    class ACTOR_API GameWorld {

    public:
        GameWorld();
        virtual ~GameWorld();

        DISABLE_COPY_MOVE(GameWorld)

        virtual any_io_executor executor() = 0;
        virtual strand<any_io_executor> getActorStrand() = 0;

        [[nodiscard]] virtual bool isRunning() const = 0;

        virtual void run(size_t num) = 0;
        virtual void terminate() = 0;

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
        auto module = make_unique<T>(std::forward<Args>(args)...);
        this->registerModule(std::move(module));
    }

    template<class T>
    requires std::derived_from<T, ServerModule>
    T *GameWorld::getModuleT(const string &name) const {
        auto *res = this->getModule(name);
        return res != nullptr ? dynamic_cast<T *>(res) : nullptr;
    }
}
