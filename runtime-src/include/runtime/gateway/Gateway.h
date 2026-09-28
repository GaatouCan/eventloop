#pragma once

#include "runtime.export.h"

#include <actor/ServerModule.h>

namespace uranus::runtime {

    using actor::ServerModule;
    using actor::GameWorld;

    class RUNTIME_API Gateway final : public ServerModule {

    public:
        explicit Gateway(GameWorld *world);
        ~Gateway() override;

        [[nodiscard]] constexpr const char *GetModuleName() const noexcept override {
            return "Gateway";
        }

        void Start() override;
        void Stop() override;
    };
}

