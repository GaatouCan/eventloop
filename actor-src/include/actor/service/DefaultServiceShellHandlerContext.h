#pragma once

#include "actor/Envelope.h"
#include "actor/service/ServiceShellHandlerContext.h"

#include <pipeline/DefaultFixedHandlerContext.h>

namespace uranus::actor::service {

    using std::exception_ptr;
    using std::error_code;

    using std::string;
    using PackageUnique = Package::PackageUnique;
    using pipeline::DefaultFixedHandlerContext;
    using pipeline::AbstractPipeline;

    class ACTOR_API DefaultServiceShellHandlerContext final : public ServiceShellHandlerContext,
                                                              public DefaultFixedHandlerContext<ActorShellHandler> {
    public:
        DefaultServiceShellHandlerContext(AbstractPipeline<ActorShellHandler> *pipeline, size_t index, string name, ActorShellHandler *handle, HandlerDeleter del);
        ~DefaultServiceShellHandlerContext() override;

        DefaultServiceShellHandlerContext(DefaultServiceShellHandlerContext &&rhs) noexcept;
        DefaultServiceShellHandlerContext &operator=(DefaultServiceShellHandlerContext &&rhs) noexcept;

        void fireServiceInitial(DataAsset *data) override;

        void fireShellActive() override;
        void fireShellInactive() override;

        void fireEnvelope(Envelope &&evl) override;
        void fireDispose(Envelope &&evl) override;

        void fireBeginProcess() override;
        void fireAfterProcess() override;

        void fireErrorCode(error_code ec) override;
        void fireException(exception_ptr ex) noexcept override;

        [[nodiscard]] AbstractActorShell *shell() const override;
        [[nodiscard]] ServiceShell *getServiceShell() const override;
        [[nodiscard]] BaseService *getService() const override;

        [[nodiscard]] GameWorld *getWorld() const override;
        [[nodiscard]] ServerModule *getModule(const string &name) const override;

        void sendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        error_code sendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void sendResponse(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
    };
}
