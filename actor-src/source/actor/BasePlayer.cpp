#include "actor/BasePlayer.h"

namespace uranus::actor {
    const AttributeKey<PlayerID> kPlayerIDKey;

    BasePlayer::BasePlayer(ActorContext *ctx)
        : BaseActor(ctx) {
    }

    BasePlayer::~BasePlayer() = default;
}
