#pragma once

#include "actor/async/AsyncActorShell.h"
#include "actor/player/BasePlayer.h"
#include "actor/player/PlayerShellOutboundInboker.h"


namespace uranus::actor::player {

    using std::weak_ptr;
    using std::shared_ptr;
    using async::AsyncActorShell;

    class PlayerChannel;

    class ACTOR_API PlayerShell final : public AsyncActorShell, public PlayerShellOutboundInvoker {

    public:
        PlayerShell() = delete;

        PlayerShell(GameWorld *world, const ExecutorID &eid);
        ~PlayerShell() override;

        DISABLE_COPY_MOVE(PlayerShell)

        void initialPlayer(const shared_ptr<PlayerChannel> &ch, const PlayerID &pid, ActorHandle &&actor, DataAsset *data = nullptr);

        void setPlayerID(const PlayerID &pid);
        [[nodiscard]] PlayerID getPlayerID() const;

        void rebindChannel(const shared_ptr<PlayerChannel> &ch);
        [[nodiscard]] shared_ptr<PlayerChannel> getBoundChannel() const noexcept;

        [[nodiscard]] PlayerShell *getPlayerShell() const override;
        [[nodiscard]] BasePlayer *getPlayer() const override;

    private:
        weak_ptr<PlayerChannel> channel_;
    };
}

