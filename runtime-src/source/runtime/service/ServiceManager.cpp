#include "runtime/service/ServiceManager.h"

namespace uranus::runtime {
    ServiceManager::ServiceManager(GameWorld *world)
        : ServerModule(world) {
    }

    ServiceManager::~ServiceManager() {
    }

    void ServiceManager::RegisterService(const string &path, const ServiceCreator &ctor) {
    }

    template<class T> requires std::derived_from<T, BaseService>
    void ServiceManager::RegisterServiceT(const string &path) {
    }

    shared_ptr<ServiceShell> ServiceManager::Find(const ServiceID &sid, bool extend_hit) const {
    }

    ServiceID ServiceManager::QueryServiceID(const string &name) const {
    }

    void ServiceManager::LaunchService(const string &path, const DataAsset *data) {
    }

    void ServiceManager::TerminateService(const ServiceID &sid) {
    }

    ServiceManager::ServiceHandle ServiceManager::CreateInstance(const string &path, ActorContext *ctx) {
    }

    void ServiceManager::UpdateCache() {
    }

    void ServiceManager::OnStart() {
    }

    void ServiceManager::OnTerminate() {
    }
}
