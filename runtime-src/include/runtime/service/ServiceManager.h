#pragma once

#include "runtime/runtime.export.h"

#include <actor/ServerModule.h>
#include <actor/service/ServiceShell.h>
#include <common/IdentAllocator.h>
#include <common/SharedLibrary.h>

#include <absl/container/flat_hash_map.h>
#include <absl/functional/any_invocable.h>


namespace uranus::runtime {

    using std::shared_ptr;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using std::make_shared;
    using std::string;
    using common::SharedLibrary;
    using common::IdentAllocator;
    using actor::DataAsset;
    using actor::GameWorld;
    using actor::ServerModule;
    using actor::ActorContext;
    using actor::service::ServiceID;
    using actor::service::BaseService;
    using actor::service::ServiceShell;
    using absl::AnyInvocable;
    using absl::flat_hash_map;

    class RUNTIME_API ServiceManager final : public ServerModule {

        using ServiceCreator = AnyInvocable<BaseService *(ActorContext *)>;
        using ServiceDeleter = AnyInvocable<void(BaseService *)>;
        using CreatorPointer = BaseService *(*)(ActorContext *);
        using DeleterPointer = void (*)(BaseService *);
        using ServiceHandle = ServiceShell::ActorHandle;

        struct ServiceCreatorNode {
            SharedLibrary lib;
            ServiceCreator ctor;
            ServiceDeleter del;
        };

    public:
        explicit ServiceManager(GameWorld *world);
        ~ServiceManager() override;

        GAMEWORLD_MODULE(ServiceManager)

        void registerService(const string &path, ServiceCreator &&ctor);

        template<class T>
        requires std::derived_from<T, BaseService>
        void registerService(const string &path);

        [[nodiscard]] shared_ptr<ServiceShell> findService(const ServiceID &sid, bool extendHit = false) const;
        [[nodiscard]] shared_ptr<ServiceShell> findService(const string &name, bool extendHit = false) const;

        [[nodiscard]] ServiceID queryServiceID(const string &name) const;

        void launchService(const string &path, DataAsset *data = nullptr);
        void shutdownService(const ServiceID &sid);

        void onStart() override;
        void onTerminate() override;

    private:
        ServiceHandle createService(const string &path, ActorContext *ctx);
        void updateCache();

    private:
        flat_hash_map<string, ServiceCreatorNode> coreCreatorMap_;
        flat_hash_map<string, ServiceCreatorNode> extendCreatorMap_;

        IdentAllocator<int32_t, true> idAlloc_;

        mutable shared_mutex serviceMutex_;
        flat_hash_map<ServiceID, shared_ptr<ServiceShell>> coreServiceMap_;
        flat_hash_map<ServiceID, shared_ptr<ServiceShell>> extendServiceMap_;

        mutable shared_mutex cacheMutex_;
        flat_hash_map<string, ServiceID> coreToID_;
        flat_hash_map<string, ServiceID> extendToID_;
    };

    template<class T>
    requires std::derived_from<T, BaseService>
    void ServiceManager::registerService(const string &path) {
        this->registerService(path, [](ActorContext *ctx) {
            return new T(ctx);
        });
    }
}
