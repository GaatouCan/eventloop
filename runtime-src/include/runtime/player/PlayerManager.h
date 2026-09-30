#pragma once

#include "runtime.export.h"

#include <actor/ServerModule.h>


namespace uranus::runtime {

    using actor::GameWorld;
    using actor::ServerModule;

    class RUNTIME_API PlayerManager final : public ServerModule {

    public:
        explicit PlayerManager(GameWorld *world);
        ~PlayerManager() override;

        [[nodiscard]] constexpr const char *GetModuleName() const noexcept override {
            return "PlayerManager";
        }

        void OnStart() override;
        void OnTerminate() override;
    };
}
