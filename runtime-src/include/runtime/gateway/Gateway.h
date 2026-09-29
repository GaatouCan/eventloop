#pragma once

#include "runtime.export.h"

#include <mutex>
#include <shared_mutex>
#include <absl/container/flat_hash_map.h>
#include <actor/ServerModule.h>
#include <network/ServerBootstrap.h>

namespace uranus::runtime {

    using actor::ServerModule;
    using actor::GameWorld;
    using network::ServerBootstrap;
    using std::unique_ptr;
    using std::shared_ptr;
    using std::make_unique;
    using std::make_shared;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using absl::flat_hash_map;

    class RUNTIME_API Gateway final : public ServerModule {

    public:
        explicit Gateway(GameWorld *world);
        ~Gateway() override;

        [[nodiscard]] constexpr const char *GetModuleName() const noexcept override {
            return "Gateway";
        }

        void OnStart() override;
        void OnTerminate() override;

    private:
        ServerBootstrap bootstrap_;
    };
}

