#pragma once

#include "actor/Envelope.h"
#include "actor/service/ServiceShellHandler.h"

namespace uranus::actor {

    using std::exception;
    using std::shared_ptr;

    class ServiceShellHandlerContext;
    class ServiceShell;
    class DataAsset;

    class ACTOR_API ServiceShellInboundHandler : public virtual ServiceShellHandler {

    public:
        ServiceShellInboundHandler();
        ~ServiceShellInboundHandler() override;

        [[nodiscard]] int GetOutboundMask() const override { return 0; }

        virtual void OnServiceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) = 0;
        virtual void OnShellActive(ServiceShellHandlerContext *ctx) = 0;
        virtual void OnShellInactive(ServiceShellHandlerContext *ctx) = 0;

        virtual void OnHandleEnvelope(ServiceShellHandlerContext *ctx, Envelope &&evl) = 0;

        virtual void OnExceptionCaught(ServiceShellHandlerContext *ctx, const exception &e) = 0;
    };
}
