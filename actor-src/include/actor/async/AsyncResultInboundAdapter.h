#pragma once

#include "actor/ActorShellInboundAdapter.h"


namespace uranus::actor::async {

    class AsyncOperate;
    class AsyncResult;

    class ACTOR_API AsyncResultInboundAdapter : public ActorShellInboundAdapter {

    public:
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) final;

    protected:
        enum class ReturnCode {
            kRelease,
            kDiscard,
        };

        virtual ReturnCode handleAsyncResult(ActorShellHandlerContext *ctx, AsyncOperate *op, AsyncResult *res) const = 0;
    };
}
