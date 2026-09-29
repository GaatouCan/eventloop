#include "runtime/config/ConfigManager.h"

namespace uranus::runtime {
    ConfigManager::ConfigManager(GameWorld *world)
        : ServerModule(world) {
    }

    ConfigManager::~ConfigManager() {
    }

    void ConfigManager::OnStart() {
    }

    void ConfigManager::OnTerminate() {
    }
}
