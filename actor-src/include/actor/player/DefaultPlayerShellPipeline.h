#pragma once

#include "actor/player/DefaultPlayerShellHandlerContext.h"
#include "actor/player/PlayerShellPipeline.h"

#include <pipeline/DefaultFixedPipeline.h>


namespace uranus::actor {

    using pipeline::DefaultFixedPipeline;

    class ACTOR_API DefaultPlayerShellPipeline final : public PlayerShellPipeline,
                                                       public DefaultFixedPipeline<DefaultPlayerShellHandlerContext> {
    public:
        explicit DefaultPlayerShellPipeline(PlayerShell *shell);
        ~DefaultPlayerShellPipeline() override;

        void FirePlayerInitial(const shared_ptr<PlayerChannel> &ch, DataAsset *data) override;
        void FireShellActive() override;
        void FireShellInactive() override;
        void FireChannelRebind(const shared_ptr<PlayerChannel> &ch) override;

        void FireEnvelope(Envelope &&evl) override;

        void FireExceptionCaught(const exception &e) override;

        [[nodiscard]] AbstractActorShell<BasePlayer, PlayerShellHandler> *GetActorShell() const override;
        [[nodiscard]] PlayerShell *GetPlayerShell() const override;
        [[nodiscard]] BasePlayer *GetPlayer() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;

        int32_t CreateTimer(PlayerTimerCallback &&cb, int64_t tick, int32_t rate) override;
        void CancelTimer(int32_t tid) override;

    private:
        PlayerShell *const shell_;
    };
}
