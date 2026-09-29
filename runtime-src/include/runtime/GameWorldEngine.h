#pragma once

#include "runtime.export.h"

#include <absl/container/flat_hash_map.h>
#include <actor/GameWorld.h>
#include <eventloop/DefaultEventLoop.h>

namespace uranus::runtime {

    using std::string;
    using std::unique_ptr;
    using std::make_unique;
    using absl::flat_hash_map;
    using eventloop::DefaultEventLoop;
    using actor::GameWorld;
    using actor::Envelope;
    using actor::ServerModule;


    class RUNTIME_API GameWorldEngine final : public GameWorld, public DefaultEventLoop<Envelope> {

    public:
        GameWorldEngine();
        ~GameWorldEngine() override;

        void RegisterModule(unique_ptr<ServerModule> &&module) override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        void Initial() override;

        void BlockingRun(int num) override;
        void AsyncRun(int num) override;

        void Shutdown() override;

    private:
        flat_hash_map<string, unique_ptr<ServerModule>> modules_;
    };
}
