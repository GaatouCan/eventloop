#pragma once

#include "actor/ActorShellInboundAdapter.h"
#include "actor/async/AsyncOperate.h"


namespace uranus::actor::async {

    class AsyncActorShell;

    class ACTOR_API AsyncInboundHandler final : public ActorShellInboundAdapter {

    public:
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;

    // protected:
    //     virtual bool handleAsyncResult(AsyncActorShell *shell, int64_t id, AsyncOperate *operate, AsyncResult *result) = 0;
    };
}
