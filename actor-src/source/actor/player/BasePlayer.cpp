#include "actor/player/BasePlayer.h"

namespace uranus::actor::player {
    const common::AttributeKey<PlayerID> kPlayerIDKey;

    BasePlayer::BasePlayer(ActorContext *ctx)
        : BaseActor(ctx) {
    }

    BasePlayer::~BasePlayer() = default;

    async::AsyncActorShell::ExecutorAdapter BasePlayer::get_executor() const noexcept {
        auto *shell = dynamic_cast<async::AsyncActorShell *>(this->getContext());
        return shell->get_executor();
    }
}
