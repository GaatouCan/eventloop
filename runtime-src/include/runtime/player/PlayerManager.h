#pragma once

#include "runtime.export.h"

#include <actor/ServerModule.h>
#include <actor/BasePlayer.h>
#include <absl/functional/any_invocable.h>


namespace uranus::runtime {

    using actor::GameWorld;
    using actor::ServerModule;
    using actor::BasePlayer;
    using actor::ActorContext;
    using absl::AnyInvocable;

    class RUNTIME_API PlayerManager final : public ServerModule {

        using PlayerCreator = AnyInvocable<BasePlayer *(ActorContext *)>;
        using PlayerDeleter = AnyInvocable<void(BasePlayer *)>;
        using CreatorPointer = BasePlayer *(*)(ActorContext *);
        using DeleterPointer = void(*)(BasePlayer *);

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
