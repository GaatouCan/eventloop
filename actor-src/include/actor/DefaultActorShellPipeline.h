#pragma once

#include "ActorShellPipeline.h"
#include "DefaultActorShellHandlerContext.h"

#include <pipeline/DefaultFixedPipeline.h>

namespace uranus::actor {

    using pipeline::DefaultFixedPipeline;

    class ACTOR_API DefaultActorShellPipeline final : public ActorShellPipeline,
                                                      public DefaultFixedPipeline<DefaultActorShellHandlerContext> {

    public:
        explicit DefaultActorShellPipeline(AbstractActorShell *shell);
        ~DefaultActorShellPipeline() override;

        void FireShellActive() override;
        void FireShellInactive() override;

        void FireEnvelope(Envelope &&evl) override;

        void FireExceptionCaught(const exception &e) override;

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;

        [[nodiscard]] AbstractActorShell *GetActorShell() const override;
        [[nodiscard]] BaseActor *GetActor() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

    private:
        AbstractActorShell *const shell_;
    };
}
