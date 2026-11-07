#pragma once

#include "Package.h"

#include <absl/functional/any_invocable.h>

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;
    using Runnable = absl::AnyInvocable<void()>;
    using std::string;

    class GameWorld;
    class ServerModule;

    class ACTOR_API ActorShellOutboundInvoker {

    public:
        ActorShellOutboundInvoker();
        virtual ~ActorShellOutboundInvoker();

        [[nodiscard]] virtual GameWorld *GetWorld() const = 0;
        [[nodiscard]] virtual ServerModule *GetModule(const string &name) const = 0;

        template<class T>
        requires std::derived_from<T, ServerModule>
        [[nodiscard]] T *GetModuleT(const string &name) const;

        virtual void SendPackage(int flag, int64_t target, PackageUnique &&pkg) = 0;
        virtual void SendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) = 0;
        virtual void SendResponse(int flag, int64_t target, int64_t sess, uint32_t tick, PackageUnique &&pkg) = 0;

        virtual void PushRunnable(Runnable &&func) = 0;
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
