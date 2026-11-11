#include "actor/player/BasePlayer.h"

namespace uranus::actor::player {
    const common::AttributeKey<PlayerID> kPlayerIDKey;

    BasePlayer::BasePlayer(ActorContext *ctx)
        : BaseActor(ctx) {
    }

    BasePlayer::~BasePlayer() = default;
}
