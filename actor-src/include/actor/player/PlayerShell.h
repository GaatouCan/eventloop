#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/BasePlayer.h"
#include "actor/player/PlayerShellHandler.h"
#include "actor/player/PlayerShellOutboundInboker.h"


namespace uranus::actor {

    using eventloop::ExecutorID;
    using std::weak_ptr;

    class PlayerChannel;

    class ACTOR_API PlayerShell final : public AbstractActorShell<BasePlayer, PlayerShellHandler>, public PlayerShellOutboundInvoker {

    public:
        PlayerShell(GameWorld *world, const ExecutorID &id);
        ~PlayerShell() override;

        void InitialPlayer(const shared_ptr<PlayerChannel> &ch, const PlayerID &pid, ActorHandle &&actor, DataAsset *data = nullptr);

        void SetPlayerID(const PlayerID &pid);
        [[nodiscard]] PlayerID GetPlayerID() const;

        void RebindChannel(const shared_ptr<PlayerChannel> &ch);
        [[nodiscard]] shared_ptr<PlayerChannel> GetBoundChannel() const;

        [[nodiscard]] PlayerShell *GetPlayerShell() const override;
        [[nodiscard]] BasePlayer *GetPlayer() const override;

        int32_t CreateTimer(PlayerTimerCallback &&cb, int64_t tick, int32_t rate) override;
        void CancelTimer(int32_t tid) override;

    private:
        weak_ptr<PlayerChannel> channel_;
    };
}

