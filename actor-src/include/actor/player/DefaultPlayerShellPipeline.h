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

        Pipeline<ActorShellHandler> &PushFront(ActorShellHandler *handler) override;
        Pipeline<ActorShellHandler> &PushBack(ActorShellHandler *handler) override;

        Pipeline<ActorShellHandler> &PushFront(const string &name, ActorShellHandler *handler) override;
        Pipeline<ActorShellHandler> &PushBack(const string &name, ActorShellHandler *handler) override;

        Pipeline<ActorShellHandler> &InsertBefore(const string &target, ActorShellHandler *handler) override;
        Pipeline<ActorShellHandler> &InsertAfter(const string &target, ActorShellHandler *handler) override;

        Pipeline<ActorShellHandler> &InsertBefore(const string &target, const string &name, ActorShellHandler *handler) override;
        Pipeline<ActorShellHandler> &InsertAfter(const string &target, const string &name, ActorShellHandler *handler) override;

        void FirePlayerInitial(const shared_ptr<PlayerChannel> &ch, DataAsset *data) override;
        void FireShellActive() override;
        void FireShellInactive() override;
        void FireChannelRebind(const shared_ptr<PlayerChannel> &ch) override;

        void FireEnvelope(Envelope &&evl) override;

        void FireExceptionCaught(const exception &e) override;

        [[nodiscard]] AbstractActorShell *GetActorShell() const override;
        [[nodiscard]] PlayerShell *GetPlayerShell() const override;
        [[nodiscard]] BasePlayer *GetPlayer() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        void SendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void SendResponse(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;

    private:
        PlayerShell *const shell_;
    };
}
