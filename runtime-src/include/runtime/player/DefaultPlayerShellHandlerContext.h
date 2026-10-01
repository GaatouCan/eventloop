#pragma once

#include "PlayerShellHandlerContext.h"

#include <actor/ActorShellPipeline.h>
#include <actor/Envelope.h>
#include <pipeline/DefaultFixedHandlerContext.h>


namespace uranus::runtime {

    using std::exception;
    using std::string;

    using actor::ActorShellHandler;
    using actor::ActorShellPipeline;
    using actor::Envelope;
    using actor::Package;
    using actor::AbstractActorShell;
    using actor::BaseActor;
    using PackageUnique = Package::PackageUnique;
    using actor::GameWorld;
    using actor::ServerModule;
    using pipeline::DefaultFixedHandlerContext;
    using pipeline::AbstractPipeline;


    class RUNTIME_API DefaultPlayerShellHandlerContext final : public PlayerShellHandlerContext,
                                                               public DefaultFixedHandlerContext<PlayerShellHandler> {
    public:
        DefaultPlayerShellHandlerContext(AbstractPipeline<PlayerShellHandler> *pipeline, size_t index, string name, PlayerShellHandler *handle);
        ~DefaultPlayerShellHandlerContext() override;

        DefaultPlayerShellHandlerContext(DefaultPlayerShellHandlerContext &&rhs) noexcept;
        DefaultPlayerShellHandlerContext &operator=(DefaultPlayerShellHandlerContext &&rhs) noexcept;

        void FireShellActive() override;
        void FireShellInactive() override;

        void FireChannelRebind(const shared_ptr<PlayerChannel> &ch) override;
        void FireEnvelope(Envelope &&evl) override;

        void FireExceptionCaught(const exception &e) override;

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;

        [[nodiscard]] AbstractActorShell<BasePlayer, PlayerShellHandler> *GetActorShell() const override;
        [[nodiscard]] PlayerShell *GetPlayerShell() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;
    };
}
