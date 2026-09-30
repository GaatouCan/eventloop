#pragma once

#include "DefaultPlayerShellHandlerContext.h"
#include "PlayerShellPipeline.h"

#include <pipeline/DefaultFixedPipeline.h>


namespace uranus::runtime {

    using pipeline::DefaultFixedPipeline;
    using actor::BaseActor;

    class RUNTIME_API DefaultPlayerShellPipeline final : public PlayerShellPipeline,
                                                         public DefaultFixedPipeline<DefaultPlayerShellHandlerContext> {
    public:
        explicit DefaultPlayerShellPipeline(PlayerShell *shell);
        ~DefaultPlayerShellPipeline() override;

        void FireShellActive() override;
        void FireShellInactive() override;
        void FireChannelRebind(const shared_ptr<PlayerChannel> &ch) override;

        void FireEnvelope(Envelope &&evl) override;
        void FireExceptionCaught(const exception &e) override;

        [[nodiscard]] AbstractActorShell *GetActorShell() const override;
        [[nodiscard]] PlayerShell *GetPlayerShell() const override;
        [[nodiscard]] BaseActor *GetActor() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        void SendPackage(int flag, int64_t target, actor::PackageUnique &&pkg) override;

    private:
        PlayerShell * const shell_;
    };
}
