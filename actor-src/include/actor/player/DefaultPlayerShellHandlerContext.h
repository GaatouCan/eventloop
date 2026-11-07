#pragma once

#include "actor/Envelope.h"
#include "actor/player/PlayerShellHandlerContext.h"

#include <pipeline/DefaultFixedHandlerContext.h>

namespace uranus::actor {

    using std::exception;
    using std::string;
    using PackageUnique = Package::PackageUnique;
    using pipeline::DefaultFixedHandlerContext;
    using pipeline::AbstractPipeline;

    class ACTOR_API DefaultPlayerShellHandlerContext final : public PlayerShellHandlerContext,
                                                             public DefaultFixedHandlerContext<ActorShellHandler> {

    public:
        DefaultPlayerShellHandlerContext(AbstractPipeline<ActorShellHandler> *pipeline, size_t index, string name, ActorShellHandler *handle);
        ~DefaultPlayerShellHandlerContext() override;

        DefaultPlayerShellHandlerContext(DefaultPlayerShellHandlerContext &&rhs) noexcept;
        DefaultPlayerShellHandlerContext &operator=(DefaultPlayerShellHandlerContext &&rhs) noexcept;

        void FirePlayerInitial(const shared_ptr<PlayerChannel> &ch, DataAsset *data) override;

        void FireShellActive() override;
        void FireShellInactive() override;

        void FireChannelRebind(const shared_ptr<PlayerChannel> &ch) override;

        void FireEnvelope(Envelope &&evl) override;

        void FireErrorCode(std::error_code ec) override;
        void FireExceptionCaught(const exception &e) override;

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        void SendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void SendResponse(int flag, int64_t target, int64_t sess, uint32_t tick, PackageUnique &&pkg) override;

        void PushRunnable(Runnable &&func) override;

        [[nodiscard]] AbstractActorShell *GetActorShell() const override;
        [[nodiscard]] PlayerShell *GetPlayerShell() const override;

        [[nodiscard]] BasePlayer *GetPlayer() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;
    };
}
