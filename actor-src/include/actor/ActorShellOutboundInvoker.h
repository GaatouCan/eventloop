#pragma once

#include "actor/Package.h"

#include <system_error>

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;
    using std::string;
    using std::error_code;

    class GameWorld;
    class ServerModule;


    class ACTOR_API ActorShellOutboundInvoker {

    public:
        ActorShellOutboundInvoker();
        virtual ~ActorShellOutboundInvoker();

        [[nodiscard]] virtual GameWorld *getWorld() const = 0;
        [[nodiscard]] virtual ServerModule *getModule(const string &name) const = 0;

        template<class T>
        requires std::derived_from<T, ServerModule>
        [[nodiscard]] T *getModuleT(const string &name) const;

        virtual void sendPackage(int flag, int64_t target, PackageUnique &&pkg) = 0;
        virtual error_code sendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) = 0;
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
