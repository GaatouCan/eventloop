#pragma once

#include "runtime.export.h"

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
    using actor::DataAsset;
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

        void RegisterService(const string &path, ServiceCreator &&ctor);

        template<class T>
        requires std::derived_from<T, BaseService>
        void RegisterServiceT(const string &path);

        [[nodiscard]] shared_ptr<ServiceShell> Find(const ServiceID &sid, bool extend_hit = false) const;


        [[nodiscard]] ServiceID QueryServiceID(const string &name) const;

        void LaunchService(const string &path, const DataAsset *data = nullptr);
        void TerminateService(const ServiceID &sid);

        void OnStart() override;
        void OnTerminate() override;

    private:
        ServiceHandle CreateInstance(const string &path, ActorContext *ctx);
        void UpdateCache();

    private:
        flat_hash_map<string, ServiceNode> core_map_;
        flat_hash_map<string, ServiceNode> extend_map_;

        IdentAllocator<int32_t, true> id_alloc_;

        mutable shared_mutex mtx_;
        flat_hash_map<ServiceID, shared_ptr<ServiceShell>> core_services_;
        flat_hash_map<ServiceID, shared_ptr<ServiceShell>> extend_services_;

        mutable shared_mutex cache_mtx_;
        flat_hash_map<string, ServiceID> core_to_id_;
        flat_hash_map<string, ServiceID> extend_to_id_;
    };

    template<class T>
    requires std::derived_from<T, BaseService>
    void ServiceManager::RegisterServiceT(const string &path) {
        this->RegisterService(path, [](ActorContext *ctx) {
            return new T(ctx);
        });
    }
}
