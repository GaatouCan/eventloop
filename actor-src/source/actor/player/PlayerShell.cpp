#include "actor/player/PlayerShell.h"
#include "actor/player/DefaultPlayerShellPipeline.h"

namespace uranus::actor {
    PlayerShell::PlayerShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
        SetPipeline<DefaultPlayerShellPipeline>(this);
    }

    PlayerShell::~PlayerShell() = default;

    void PlayerShell::InitialPlayer(const shared_ptr<PlayerChannel> &ch, const PlayerID &pid, ActorHandle &&actor,
                                    const DataAsset *data) {
        channel_ = ch;
        SetPlayerID(pid);

        InitialActor(std::move(actor), data);

        if (auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(GetPipeline())) {
            pipeline->FirePlayerInitial(ch);
        }
    }

    void PlayerShell::SetPlayerID(const PlayerID &pid) {
        SetAttribute(kPlayerIDKey, pid);
    }

    PlayerID PlayerShell::GetPlayerID() const {
        return Attribute(kPlayerIDKey).value_or(kInvalidPlayerID);
    }

    void PlayerShell::RebindChannel(const shared_ptr<PlayerChannel> &ch) {
        channel_ = ch;

        if (auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(GetPipeline())) {
            pipeline->FireChannelRebind(ch);
        }

        if (auto *plr = this->GetActor()) {
            plr->OnReconnect();
        }
    }

    shared_ptr<PlayerChannel> PlayerShell::GetBoundChannel() const {
        return channel_.lock();
    }

    PlayerShell *PlayerShell::GetPlayerShell() const {
        return nullptr;
    }

    BasePlayer *PlayerShell::GetPlayer() const {
        return this->GetActor();
    }

    int32_t PlayerShell::CreateTimer(PlayerTimerCallback &&cb, const int64_t tick, const int64_t rate) {
        if (auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(GetPipeline())) {
            return pipeline->CreateTimer(std::move(cb), tick, rate);
        }
        return -1;
    }

    void PlayerShell::CancelTimer(const int32_t tid) {
        if (auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(GetPipeline())) {
            pipeline->CancelTimer(tid);
        }
    }
}
