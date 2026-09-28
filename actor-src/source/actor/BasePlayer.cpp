#include "actor/BasePlayer.h"

namespace uranus::actor {
    BasePlayer::BasePlayer(ActorContext *ctx)
        : BaseActor(ctx) {
    }

    BasePlayer::~BasePlayer() = default;
}
