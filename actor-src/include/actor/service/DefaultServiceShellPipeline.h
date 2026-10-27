#pragma once

#include "actor/service/DefaultServiceShellHandlerContext.h"
#include "actor/service/ServiceShellPipeline.h"

#include <pipeline/DefaultFixedPipeline.h>

namespace uranus::actor {

    using pipeline::DefaultFixedPipeline;

    class ACTOR_API DefaultServiceShellPipeline final : public ServiceShellPipeline,
                                                        public DefaultFixedPipeline<DefaultServiceShellHandlerContext> {

    public:
        explicit DefaultServiceShellPipeline(ServiceShell *shell);
        ~DefaultServiceShellPipeline() override;

        Pipeline<ActorShellHandler> &PushFront(ActorShellHandler *handler) override;
        Pipeline<ActorShellHandler> &PushBack(ActorShellHandler *handler) override;

        Pipeline<ActorShellHandler> &PushFront(const string &name, ActorShellHandler *handler) override;
        Pipeline<ActorShellHandler> &PushBack(const string &name, ActorShellHandler *handler) override;

        Pipeline<ActorShellHandler> &InsertBefore(const string &target, ActorShellHandler *handler) override;
        Pipeline<ActorShellHandler> &InsertAfter(const string &target, ActorShellHandler *handler) override;

        Pipeline<ActorShellHandler> &InsertBefore(const string &target, const string &name, ActorShellHandler *handler) override;
        Pipeline<ActorShellHandler> &InsertAfter(const string &target, const string &name, ActorShellHandler *handler) override;

        void FireShellInitial(DataAsset *data) override;
        void FireShellActive() override;
        void FireShellInactive() override;

        void FireEnvelope(Envelope &&evl) override;

        void FireExceptionCaught(const exception &e) override;

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        void SendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void SendResponse(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;

        [[nodiscard]] ServiceShell *GetServiceShell() const override;
        [[nodiscard]] AbstractActorShell *GetActorShell() const override;
        [[nodiscard]] BaseService *GetService() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

    private:
        ServiceShell * const shell_;
    };
}
