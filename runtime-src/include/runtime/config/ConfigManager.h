#pragma once

#include "LogicConfig.h"

#include <actor/ServerModule.h>

namespace uranus::runtime {

    using actor::ServerModule;
    using actor::GameWorld;

    class RUNTIME_API ConfigManager final : public ServerModule {
    public:
        explicit ConfigManager(GameWorld *world);
        ~ConfigManager() override;

        [[nodiscard]] constexpr const char *GetModuleName() const noexcept override {
            return "ConfigManager";
        }

        void OnStart() override;
        void OnTerminate() override;
    };
}
