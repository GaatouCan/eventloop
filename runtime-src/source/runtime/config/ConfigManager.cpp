#include "runtime/config/ConfigManager.h"

#include <actor/GameWorld.h>
#include <spdlog/spdlog.h>
#include <yaml-cpp/yaml.h>

#include <utility>


namespace uranus::runtime {

    ConfigManager::ConfigManager(GameWorld *world, string path)
        : ServerModule(world),
          config_path_(std::move(path)) {
        SPDLOG_INFO("Using configuration file: {}", config_path_);
        config_ = YAML::LoadFile(config_path_);

        assert(!config_["server"].IsNull());
        assert(!config_["server"]["network"].IsNull());
        assert(!config_["server"]["network"]["port"].IsNull());
        assert(!config_["server"]["network"]["threads"].IsNull());

        assert(!config_["server"]["worker"].IsNull());
        assert(!config_["server"]["worker"]["threads"].IsNull());

        assert(!config_["server"]["service"].IsNull());
        assert(config_["server"]["service"]["core"] && config_["server"]["service"]["core"].IsSequence());

        server_id_ = config_["server"]["server_id"].as<int32_t>();
        SPDLOG_INFO("Load configuration file success");
    }

    ConfigManager::~ConfigManager() = default;

    const YAML::Node &ConfigManager::GetServerConfig() const {
        return config_;
    }

    void ConfigManager::RegisterConfig(unique_ptr<LogicConfig> &&config) {
        if (config == nullptr)
            return;

        if (logic_configs_.contains(config->GetConfigPath())) {
            SPDLOG_CRITICAL("Logic config already registered: {}", config->GetConfigPath());
            exit(-1);
        }

        logic_configs_[config->GetConfigPath()] = std::move(config);
    }

    const LogicConfig *ConfigManager::Find(const string &path) const {
        const auto iter = logic_configs_.find(path);
        return iter != logic_configs_.end() ? iter->second.get() : nullptr;
    }

    void ConfigManager::OnStart() {
        for (const auto &[path, logic]: logic_configs_) {
            if (const int res = logic->Load(); res != 0) {
                SPDLOG_CRITICAL("Failed to reload config file: {}, result = {}", path, res);
                exit(-1);
            }
        }
    }

    void ConfigManager::OnTerminate() {
    }
}
