#pragma once

#include "actor/player/DefaultPlayerShellHandlerContext.h"
#include "actor/player/PlayerShellPipeline.h"

#include <pipeline/DefaultFixedPipeline.h>


namespace uranus::actor::player {

    using std::exception_ptr;
    using std::error_code;

    using pipeline::DefaultFixedPipeline;

    class ACTOR_API DefaultPlayerShellPipeline final : public PlayerShellPipeline,
                                                       public DefaultFixedPipeline<DefaultPlayerShellHandlerContext> {

    public:
        explicit DefaultPlayerShellPipeline(PlayerShell *shell);
        ~DefaultPlayerShellPipeline() override;

        void firePlayerInitial(const shared_ptr<PlayerChannel> &ch, DataAsset *data) override;
        void fireShellActive() override;
        void fireShellInactive() override;
        void fireChannelRebind(const shared_ptr<PlayerChannel> &ch) override;

        void fireEnvelope(Envelope &&evl) override;
        void fireDispose(Envelope &&evl) override;

        void fireBeginProcess() override;
        void fireAfterProcess() override;

        void fireErrorCode(error_code ec) override;
        void fireException(exception_ptr ex) noexcept override;

        [[nodiscard]] AbstractActorShell *shell() const override;
        [[nodiscard]] PlayerShell *getPlayerShell() const override;
        [[nodiscard]] BasePlayer *getPlayer() const override;

        [[nodiscard]] GameWorld *getWorld() const override;
        [[nodiscard]] ServerModule *getModule(const string &name) const override;

        void sendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        error_code sendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void sendResponse(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;

    private:
        PlayerShell *const shell_;
    };
}
