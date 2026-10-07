#pragma once

#include "runtime.export.h"

#include <actor/ServerModule.h>
#include <actor/service/ServiceShell.h>
#include <common/SharedLibrary.h>

#include <absl/container/flat_hash_map.h>
#include <absl/functional/any_invocable.h>


namespace uranus::runtime {

    using actor::GameWorld;
    using actor::ServerModule;
    using actor::ActorContext;
    using actor::ServiceID;
    using actor::BaseService;
    using actor::ServiceShell;
    using absl::AnyInvocable;
    using absl::flat_hash_map;

    class RUNTIME_API ServiceManager final : public ServerModule {

        using ServiceCreator = AnyInvocable<BaseService *(ActorContext *)>;
        using ServiceDeleter = AnyInvocable<void(BaseService *)>;
        using CreatorPointer = BaseService *(*)(ActorContext *);
        using DeleterPointer = void (*)(BaseService *);
        using ServiceHandle = ServiceShell::ActorHandle;

        struct ServiceNode {
            SharedLibrary lib;
            ServiceCreator ctor;
            ServiceDeleter del;
        };

    public:
        explicit ServiceManager(GameWorld *world);
        ~ServiceManager() override;

        GAMEWORLD_MODULE(ServiceManager)

        void OnStart() override;
        void OnTerminate() override;
    };
}
