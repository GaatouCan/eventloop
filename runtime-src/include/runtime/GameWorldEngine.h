#pragma once

#include "runtime.export.h"

#include <actor/GameWorld.h>
#include <eventloop/DefaultEventLoop.h>

namespace uranus::runtime {

    using actor::GameWorld;
    using actor::Envelope;
    using actor::ServerModule;
    using std::unique_ptr;
    using std::make_unique;
    using std::string;
    using eventloop::DefaultEventLoop;

    class RUNTIME_API GameWorldEngine final : public GameWorld, public DefaultEventLoop<Envelope> {

    public:
        void RegisterModule(unique_ptr<ServerModule> &&module) override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        void BlockingRun(int num) override;
        void AsyncRun(int num) override;

        void Shutdown() override;
    };
}
