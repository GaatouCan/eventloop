#include "actor/player/PlayerShell.h"
#include "actor/player/DefaultPlayerShellPipeline.h"

namespace uranus::actor::player {

    using std::memory_order_relaxed;
    using std::memory_order_acquire;
    using std::memory_order_release;
    using std::memory_order_acq_rel;

    PlayerShell::PlayerShell(GameWorld *world, const ExecutorID &eid)
        : AbstractActorShell(world, eid) {
        setPipeline<DefaultPlayerShellPipeline>(this);
    }

    PlayerShell::~PlayerShell() = default;

    void PlayerShell::initialPlayer(
        const shared_ptr<PlayerChannel> &ch,
        const PlayerID &pid,
        ActorHandle &&actor,
        DataAsset *data
    ) {

        channel_ = ch;
        setPlayerID(pid);

        initialActor(std::move(actor));

        if (auto *p = dynamic_cast<PlayerShellPipeline *>(pipeline())) {
            p->firePlayerInitial(ch, data);
        }
    }

    void PlayerShell::setPlayerID(const PlayerID &pid) {
        setAttr(kPlayerIDKey, pid);
    }

    PlayerID PlayerShell::getPlayerID() const {
        return attr(kPlayerIDKey).value_or(kInvalidPlayerID);
    }

    void PlayerShell::rebindChannel(const shared_ptr<PlayerChannel> &ch) {
        // runInStrand([self = std::dynamic_pointer_cast<PlayerShell>(shared_from_this()), ch] {
        //     self->channel_ = ch;
        //
        //     if (auto *p = dynamic_cast<PlayerShellPipeline *>(self->pipeline())) {
        //         p->fireChannelRebind(ch);
        //     }
        // });
        // TODO
    }

    shared_ptr<PlayerChannel> PlayerShell::getBoundChannel() const {
        return channel_.lock();
    }

    PlayerShell *PlayerShell::getPlayerShell() const {
        return nullptr;
    }

    BasePlayer *PlayerShell::getPlayer() const {
        return dynamic_cast<BasePlayer *>(getActor());
    }
}
