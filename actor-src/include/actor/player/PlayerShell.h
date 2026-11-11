#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/player/BasePlayer.h"
#include "actor/player/PlayerShellOutboundInboker.h"


namespace uranus::actor::player {

    using std::weak_ptr;

    class PlayerChannel;

    class ACTOR_API PlayerShell final : public AbstractActorShell, public PlayerShellOutboundInvoker {

    public:
        explicit PlayerShell(GameWorld *world);
        ~PlayerShell() override;

        void initial(const shared_ptr<PlayerChannel> &ch, const PlayerID &pid, ActorHandle &&actor, DataAsset *data = nullptr);

        void setPlayerID(const PlayerID &pid);
        [[nodiscard]] PlayerID getPlayerID() const;

        void rebindChannel(const shared_ptr<PlayerChannel> &ch);
        [[nodiscard]] shared_ptr<PlayerChannel> getBoundChannel() const;

        [[nodiscard]] PlayerShell *getPlayerShell() const override;
        [[nodiscard]] BasePlayer *getPlayer() const override;

    private:
        weak_ptr<PlayerChannel> channel_;
    };
}

