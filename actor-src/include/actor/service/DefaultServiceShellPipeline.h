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

        void FireShellInitial(const DataAsset *data) override;
        void FireShellActive() override;
        void FireShellInactive() override;

        void FireEnvelope(Envelope &&evl) override;

        void FireErrorCode(std::error_code ec) override;
        void FireExceptionCaught(const exception &e) override;

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        void SendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void SendResponse(int flag, int64_t target, int64_t sess, uint32_t tick, PackageUnique &&pkg) override;

        void PushRunnable(Runnable &&func) override;

        [[nodiscard]] ServiceShell *GetServiceShell() const override;
        [[nodiscard]] AbstractActorShell *GetActorShell() const override;
        [[nodiscard]] BaseService *GetService() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

    private:
        ServiceShell * const shell_;
    };
}
