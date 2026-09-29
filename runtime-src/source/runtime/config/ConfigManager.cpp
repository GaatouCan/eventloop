#include "runtime/config/ConfigManager.h"

#include <spdlog/spdlog.h>

namespace uranus::runtime {
    ConfigManager::ConfigManager(GameWorld *world)
        : ServerModule(world),
          server_id_(-1) {
    }

    ConfigManager::~ConfigManager() {
    }

    void ConfigManager::RegisterConfig(unique_ptr<LogicConfig> &&config) {
        if (config == nullptr)
            return;

        if (logic_configs_.contains(config->GetConfigPath())) {
            SPDLOG_ERROR("Logic config already registered: {}", config->GetConfigPath());
            exit(-1);
        }

        logic_configs_[config->GetConfigPath()] = std::move(config);
    }

    const LogicConfig *ConfigManager::Find(const string &path) const {
        const auto iter = logic_configs_.find(path);
        return iter != logic_configs_.end() ? iter->second.get() : nullptr;
    }

    void ConfigManager::OnStart() {
    }

    void ConfigManager::OnTerminate() {
    }
}
