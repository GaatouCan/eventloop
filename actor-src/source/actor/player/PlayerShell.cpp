#include "actor/player/PlayerShell.h"
#include "actor/player/DefaultPlayerShellPipeline.h"

namespace uranus::actor {
    PlayerShell::PlayerShell(GameWorld *world)
        : AsyncActorShell(world) {
        SetPipeline<DefaultPlayerShellPipeline>(this);
    }

    PlayerShell::~PlayerShell() = default;

    void PlayerShell::InitialPlayer(
        const shared_ptr<PlayerChannel> &ch,
        const PlayerID &pid,
        ActorHandle &&actor,
        DataAsset *data
    ) {
        channel_ = ch;
        SetPlayerID(pid);

        InitialActor(std::move(actor));

        if (auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(GetPipeline())) {
            pipeline->FirePlayerInitial(ch, data);
        }
    }

    void PlayerShell::SetPlayerID(const PlayerID &pid) {
        SetAttribute(kPlayerIDKey, pid);
    }

    PlayerID PlayerShell::GetPlayerID() const {
        return Attribute(kPlayerIDKey).value_or(kInvalidPlayerID);
    }

    void PlayerShell::RebindChannel(const shared_ptr<PlayerChannel> &ch) {
        PushRunnable([self = std::dynamic_pointer_cast<PlayerShell>(shared_from_this()), ch] {
            self->channel_ = ch;

            if (auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(self->GetPipeline())) {
                pipeline->FireChannelRebind(ch);
            }

            if (auto *plr = self->GetPlayer(); plr != nullptr && ch != nullptr) {
                plr->OnReconnect();
            }
        });
    }

    shared_ptr<PlayerChannel> PlayerShell::GetBoundChannel() const {
        return channel_.lock();
    }

    PlayerShell *PlayerShell::GetPlayerShell() const {
        return nullptr;
    }

    BasePlayer *PlayerShell::GetPlayer() const {
        return dynamic_cast<BasePlayer *>(this->GetActor());
    }
}
