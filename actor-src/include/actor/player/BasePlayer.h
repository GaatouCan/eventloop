#pragma once

#include "actor/BaseActor.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/player/PlayerID.h"

#include <common/AttributeKey.h>

namespace uranus::actor::player {

    ACTOR_API extern const common::AttributeKey<PlayerID> kPlayerIDKey;

    class ACTOR_API BasePlayer : public BaseActor {

    public:
        explicit BasePlayer(ActorContext *ctx);
        ~BasePlayer() override;

        virtual void onReconnect() = 0;

        [[nodiscard]] async::AsyncActorShell::ExecutorAdapter get_executor() const noexcept;
    };
}
