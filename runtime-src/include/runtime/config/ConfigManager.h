#pragma once

#include "LogicConfig.h"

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

    class RUNTIME_API ConfigManager final : public ServerModule {
    public:
        explicit ConfigManager(GameWorld *world);
        ~ConfigManager() override;

        [[nodiscard]] constexpr const char *GetModuleName() const noexcept override {
            return "ConfigManager";
        }

        void SetConfigPath(const string &path);

        [[nodiscard]] const YAML::Node &GetServerConfig() const;
        [[nodiscard]] int32_t GetServerID() const { return server_id_; }

        void RegisterConfig(unique_ptr<LogicConfig> &&config);

        template<class T, class... Args>
        requires std::derived_from<T, LogicConfig>
        void RegisterConfigT(Args&&... args);

        [[nodiscard]] const LogicConfig *Find(const string &path) const;

        template<class T>
        requires std::derived_from<T, LogicConfig>
        [[nodiscard]] const T *FindT(const string &path) const;

        void OnStart() override;
        void OnTerminate() override;

    private:
        string config_path_;
        YAML::Node config_;

        int32_t server_id_;
        flat_hash_map<string, unique_ptr<LogicConfig>> logic_configs_;
    };

    template<class T, class ... Args>
    requires std::derived_from<T, LogicConfig>
    void ConfigManager::RegisterConfigT(Args &&...args) {
        this->RegisterConfig(make_unique<T>(std::forward<Args>(args)...));
    }

    template<class T>
    requires std::derived_from<T, LogicConfig>
    const T *ConfigManager::FindT(const string &path) const {
        const auto *res = this->Find(path);
        return res == nullptr ? nullptr : dynamic_cast<const T *>(res);
    }
}
