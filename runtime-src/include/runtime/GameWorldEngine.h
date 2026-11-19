#pragma once

#include "runtime/runtime.export.h"

#include <vector>
#include <absl/container/flat_hash_map.h>
#include <actor/DefaultGameWorld.h>


namespace uranus::runtime {

    using actor::DefaultGameWorld;
    using actor::ServerModule;
    using std::unique_ptr;
    using std::make_unique;
    using absl::flat_hash_map;
    using std::vector;
    using std::string;

    class RUNTIME_API GameWorldEngine final : public DefaultGameWorld {

    public:
        GameWorldEngine();
        ~GameWorldEngine() override;

        void registerModule(unique_ptr<ServerModule> &&module) override;
        [[nodiscard]] ServerModule *getModule(const string &name) const override;

        void run(int num) override;
        void shutdownGracefully() override;

    private:
        flat_hash_map<string, unique_ptr<ServerModule>> modules_;
        vector<ServerModule *> ordered_;
    };
}
