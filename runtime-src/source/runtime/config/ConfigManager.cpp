#include "runtime/config/ConfigManager.h"

#include <utility>
#include <actor/GameWorld.h>
#include <spdlog/spdlog.h>
#include <yaml-cpp/yaml.h>


namespace uranus::runtime {

    ConfigManager::ConfigManager(GameWorld *world, string path)
        : ServerModule(world),
          configPath_(std::move(path)) {
        SPDLOG_INFO("Using configuration file: {}", configPath_);
        config_ = YAML::LoadFile(configPath_);

        assert(!config_["server"].IsNull());
        assert(!config_["server"]["network"].IsNull());
        assert(!config_["server"]["network"]["port"].IsNull());
        assert(!config_["server"]["network"]["threads"].IsNull());

        assert(!config_["server"]["worker"].IsNull());
        assert(!config_["server"]["worker"]["threads"].IsNull());

        assert(!config_["player"].IsNull());
        assert(!config_["player"]["handler"].IsNull() && config_["player"]["handler"].IsSequence());

        assert(!config_["service"].IsNull());
        assert(config_["service"]["core"] && config_["service"]["core"].IsSequence());

        serverID_ = config_["server"]["server_id"].as<int32_t>();
        SPDLOG_INFO("Load configuration file success");
    }

    ConfigManager::~ConfigManager() = default;

    const YAML::Node &ConfigManager::getServerConfig() const {
        return config_;
    }

    void ConfigManager::registerLogicConfig(unique_ptr<LogicConfig> &&config) {
        if (config == nullptr)
            return;

        if (logicConfigMap_.contains(config->path())) {
            SPDLOG_CRITICAL("Logic config already registered: {}", config->path());
            exit(-1);
        }

        logicConfigMap_[config->path()] = std::move(config);
    }

    const LogicConfig *ConfigManager::findLogicConfig(const string &path) const {
        const auto iter = logicConfigMap_.find(path);
        return iter != logicConfigMap_.end() ? iter->second.get() : nullptr;
    }

    void ConfigManager::onStart() {
        for (const auto &[path, logic]: logicConfigMap_) {
            if (const int res = logic->load(); res != 0) {
                SPDLOG_CRITICAL("Failed to reload config file: {}, result = {}", path, res);
                exit(-1);
            }
        }
    }

    void ConfigManager::onTerminate() {
    }
}
