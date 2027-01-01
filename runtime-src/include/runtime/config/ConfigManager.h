#pragma once

#include "runtime/config/LogicConfig.h"

#include <memory>
#include <absl/container/flat_hash_map.h>
#include <actor/ServerModule.h>
#include <yaml-cpp/node/node.h>


namespace uranus::runtime {

    using actor::ServerModule;
    using actor::GameWorld;
    using std::unique_ptr;
    using std::make_unique;
    using std::string;
    using absl::flat_hash_map;

    inline constexpr auto kServerConfigFile = "config/server.yaml";

    class RUNTIME_API ConfigManager : public ServerModule {

    public:
        explicit ConfigManager(GameWorld *world, string path = kServerConfigFile);
        ~ConfigManager() override;

        GAMEWORLD_MODULE(ConfigManager)

        [[nodiscard]] const YAML::Node &getServerConfig() const;
        [[nodiscard]] int32_t getServerID() const { return serverID_; }

        void registerLogicConfig(unique_ptr<LogicConfig> &&config);

        template<class T, class... Args>
        requires std::derived_from<T, LogicConfig>
        void registerLogicConfigT(Args&&... args);

        [[nodiscard]] const LogicConfig *findLogicConfig(const string &path) const;

        template<class T>
        requires std::derived_from<T, LogicConfig>
        [[nodiscard]] const T *findLogicConfigT(const string &path) const;

        void onStart() override;
        void onTerminate() override;

    private:
        string configPath_;
        YAML::Node config_;

        int32_t serverID_;
        flat_hash_map<string, unique_ptr<LogicConfig>> logicConfigMap_;
    };

    template<class T, class ... Args>
    requires std::derived_from<T, LogicConfig>
    void ConfigManager::registerLogicConfigT(Args &&...args) {
        this->registerLogicConfig(make_unique<T>(std::forward<Args>(args)...));
    }

    template<class T>
    requires std::derived_from<T, LogicConfig>
    const T *ConfigManager::findLogicConfigT(const string &path) const {
        const auto *res = this->findLogicConfig(path);
        return res == nullptr ? nullptr : dynamic_cast<const T *>(res);
    }
}
