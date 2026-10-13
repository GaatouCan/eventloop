#pragma once

#include "runtime.export.h"

#include <actor/DefaultGameWorld.h>
#include <eventloop/DefaultEventLoop.h>

#include <vector>
#include <absl/container/flat_hash_map.h>

namespace uranus::runtime {

    using std::string;
    using std::unique_ptr;
    using std::make_unique;
    using std::vector;
    using absl::flat_hash_map;
    using eventloop::DefaultEventLoop;
    using actor::DefaultGameWorld;
    using actor::Envelope;
    using actor::ServerModule;


    class RUNTIME_API GameWorldEngine final : public DefaultGameWorld {

    public:
        GameWorldEngine();
        ~GameWorldEngine() override;

        void RegisterModule(unique_ptr<ServerModule> &&module) override;

        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        void Run(int num) override;
        void Start(int num) override;

        void ShutdownGracefully() override;

    private:
        flat_hash_map<string, unique_ptr<ServerModule>> modules_;
        vector<ServerModule *> ordered_;
    };
}
