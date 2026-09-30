#include "runtime/config/ConfigManager.h"

#include <actor/GameWorld.h>
#include <spdlog/spdlog.h>
#include <yaml-cpp/yaml.h>

namespace uranus::runtime {
    static constexpr auto kServerConfigFile = "config/server.yaml";

    ConfigManager::ConfigManager(GameWorld *world)
        : ServerModule(world),
          server_id_(-1) {
    }

    ConfigManager::~ConfigManager() = default;

    void ConfigManager::SetConfigPath(const string &path) {
        if (GetWorld()->IsRunning())
            return;
        config_path_ = path;
    }

    const YAML::Node &ConfigManager::GetServerConfig() const {
        return config_;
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
        if (config_path_.empty()) {
            config_path_ = kServerConfigFile;
        }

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

        for (const auto &[path, logic]: logic_configs_) {
            if (const int res = logic->Load(); res != 0) {
                SPDLOG_ERROR("Failed to reload config file: {}, result = {}", path, res);
                exit(-1);
            }
        }
    }

    void ConfigManager::OnTerminate() {
    }
}
