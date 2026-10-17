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

        void FireShellInitial(DataAsset *data) override;
        void FireShellActive() override;
        void FireShellInactive() override;

        void FireEnvelope(Envelope &&evl) override;

        void FireExceptionCaught(const exception &e) override;

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;

        [[nodiscard]] ServiceShell *GetServiceShell() const override;
        [[nodiscard]] AbstractActorShell<BaseService, ServiceShellHandler> *GetActorShell() const override;
        [[nodiscard]] BaseService *GetService() const override;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        int32_t CreateTimer(ServiceTimerCallback &&cb, int64_t tick, int32_t rate) override;
        void CancelTimer(int32_t tid) override;

    private:
        ServiceShell * const shell_;
    };
}
