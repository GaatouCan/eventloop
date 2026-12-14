#pragma once

#include "actor/ActorShellInboundAdapter.h"
#include "actor/async/AsyncOperate.h"
#include "actor/async/AsyncResult.h"


namespace uranus::actor::async {

    class AsyncActorShell;

    class ACTOR_API AsyncInboundAdapter : public ActorShellInboundAdapter {

    public:
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) final;

    protected:
        virtual bool handleAsyncResult(AsyncActorShell *shell, int64_t id, AsyncOperate *operate, AsyncResult *result) = 0;
    };
}
