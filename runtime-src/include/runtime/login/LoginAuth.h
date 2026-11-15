#pragma once

#include "runtime/runtime.export.h"

#include <actor/ServerModule.h>
#include <actor/player/PlayerChannel.h>

namespace uranus::runtime {

    using actor::GameWorld;
    using actor::ServerModule;
    using actor::player::PlayerChannel;
    using PackageUnique = actor::Package::PackageUnique;
    using std::shared_ptr;

    class RUNTIME_API LoginAuth : public ServerModule {

    public:
        explicit LoginAuth(GameWorld *world);
        ~LoginAuth() override;

        GAMEWORLD_MODULE(LoginAuth)

        virtual void OnLoginRequest(const shared_ptr<PlayerChannel> &ch, PackageUnique &&pkg) = 0;
        virtual void OnLogoutRequest(const shared_ptr<PlayerChannel> &ch, PackageUnique &&pkg) = 0;
    };
}
