#pragma once

#include "actor/service/DefaultServiceShellHandlerContext.h"
#include "actor/service/ServiceShellPipeline.h"

#include <pipeline/DefaultFixedPipeline.h>

namespace uranus::actor::service {

    using std::exception_ptr;
    using std::error_code;

    using pipeline::DefaultFixedPipeline;

    class ACTOR_API DefaultServiceShellPipeline final : public ServiceShellPipeline,
                                                        public DefaultFixedPipeline<DefaultServiceShellHandlerContext> {

    public:
        explicit DefaultServiceShellPipeline(ServiceShell *shell);
        ~DefaultServiceShellPipeline() override;

        void fireServiceInitial(DataAsset *data) override;
        void fireShellActive() override;
        void fireShellInactive() override;

        void fireEnvelope(Envelope &&evl) override;
        void fireDispose(Envelope &&evl) override;

        void fireBeginProcess() override;
        void fireAfterProcess() override;

        void fireErrorCode(error_code ec) override;
        void fireException(exception_ptr ex) noexcept override;

        void sendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        error_code sendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void sendResponse(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;

        [[nodiscard]] ServiceShell *getServiceShell() const override;
        [[nodiscard]] AbstractActorShell *shell() const override;
        [[nodiscard]] BaseService *getService() const override;

        [[nodiscard]] GameWorld *getWorld() const override;
        [[nodiscard]] ServerModule *getModule(const string &name) const override;

    private:
        ServiceShell * const shell_;
    };
}
