#include "runtime/service/ServiceManager.h"

namespace uranus::runtime {
    ServiceManager::ServiceManager(GameWorld *world)
        : ServerModule(world) {
    }

    ServiceManager::~ServiceManager() {
    }

    void ServiceManager::OnStart() {
    }

    void ServiceManager::OnTerminate() {
    }
}
