#pragma once

#include "Package.h"

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;
    using std::string;

    class GameWorld;
    class ServerModule;
    class BaseActor;

    class ACTOR_API ActorShellOutboundInvoker {

    public:
        ActorShellOutboundInvoker();
        virtual ~ActorShellOutboundInvoker();

        [[nodiscard]] virtual GameWorld *GetWorld() const = 0;
        [[nodiscard]] virtual ServerModule *GetModule(const string &name) const = 0;
        [[nodiscard]] virtual BaseActor *GetActor() const = 0;

        template<class T>
        requires std::derived_from<T, ServerModule>
        [[nodiscard]] T *GetModuleT(const string &name) const;

        virtual void SendPackage(int flag, int64_t target, PackageUnique &&pkg) = 0;
    };

    template<class T>
    requires std::derived_from<T, ServerModule>
    T *ActorShellOutboundInvoker::GetModuleT(const string &name) const {
        if (auto *module = this->GetModule(name); module != nullptr) {
            return dynamic_cast<T *>(module);
        }
        return nullptr;
    }
}
