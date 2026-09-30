#pragma once

#include "ActorShellHandlerContext.h"

#include <pipeline/DefaultFixedHandlerContext.h>

namespace uranus::actor {

    using pipeline::DefaultFixedHandlerContext;
    using pipeline::AbstractPipeline;
    using std::string;

    class ACTOR_API DefaultActorShellHandlerContext final : public ActorShellHandlerContext,
                                                            public DefaultFixedHandlerContext<ActorShellHandler> {
    public:
        DefaultActorShellHandlerContext(AbstractPipeline<ActorShellHandler> *pipeline, size_t index, string name, ActorShellHandler *handle);
        ~DefaultActorShellHandlerContext() override;

        DefaultActorShellHandlerContext(DefaultActorShellHandlerContext &&rhs) noexcept;
        DefaultActorShellHandlerContext &operator=(DefaultActorShellHandlerContext &&rhs) noexcept;

        void FireShellActive() override;
        void FireShellInactive() override;

        void FireEnvelope(Envelope &&evl) override;

        void FireExceptionCaught(const exception &e) override;

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;

        [[nodiscard]] AbstractActorShell *GetActorShell() const override;
        [[nodiscard]] BaseActor *GetActor() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;
    };
}
