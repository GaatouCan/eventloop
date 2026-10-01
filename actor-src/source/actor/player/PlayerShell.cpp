#include "actor/player/PlayerShell.h"
#include "actor/player/DefaultPlayerShellPipeline.h"

namespace uranus::actor {
    PlayerShell::PlayerShell(DefaultEventLoop<Envelope> *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
        SetPipeline<DefaultPlayerShellPipeline>(this);
    }

    PlayerShell::~PlayerShell() {
    }

    void PlayerShell::InitialPlayer(ActorHandle &&actor, const DataAsset *data, const shared_ptr<PlayerChannel> &ch) {
        InitialActor(std::move(actor), data);

        channel_ = ch;
        dynamic_cast<PlayerShellPipeline *>(GetPipeline())->FirePlayerInitial(ch);
    }

    void PlayerShell::SetPlayerID(const PlayerID &pid) {
        this->SetAttribute(kPlayerIDKey, pid);
    }

    PlayerID PlayerShell::GetPlayerID() const {
        return Attribute(kPlayerIDKey).value_or(kInvalidPlayerID);
    }
}
