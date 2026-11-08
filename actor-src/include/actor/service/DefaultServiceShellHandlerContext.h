#pragma once

#include "actor/Envelope.h"
#include "actor/service/ServiceShellHandlerContext.h"

#include <pipeline/DefaultFixedHandlerContext.h>

namespace uranus::actor {

    using std::exception;
    using std::string;
    using PackageUnique = Package::PackageUnique;
    using pipeline::DefaultFixedHandlerContext;
    using pipeline::AbstractPipeline;

    class ACTOR_API DefaultServiceShellHandlerContext final : public ServiceShellHandlerContext,
                                                              public DefaultFixedHandlerContext<ActorShellHandler> {
    public:
        DefaultServiceShellHandlerContext(AbstractPipeline<ActorShellHandler> *pipeline, size_t index, string name, ActorShellHandler *handle);
        ~DefaultServiceShellHandlerContext() override;

        DefaultServiceShellHandlerContext(DefaultServiceShellHandlerContext &&rhs) noexcept;
        DefaultServiceShellHandlerContext &operator=(DefaultServiceShellHandlerContext &&rhs) noexcept;

        void FireShellInitial(const DataAsset *data) override;

        void FireShellActive() override;
        void FireShellInactive() override;

        void FireEnvelope(Envelope &&evl) override;

        void FireErrorCode(std::error_code ec) override;
        void FireExceptionCaught(const exception &e) override;

        [[nodiscard]] AbstractActorShell *GetActorShell() const override;
        [[nodiscard]] ServiceShell *GetServiceShell() const override;
        [[nodiscard]] BaseService *GetService() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        void SendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void SendResponse(int flag, int64_t target, int64_t sess, uint32_t tick, PackageUnique &&pkg) override;

        void PushRunnable(Runnable &&func) override;
    };
}
