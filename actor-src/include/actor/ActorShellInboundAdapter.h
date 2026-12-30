#pragma once

#include "actor/ActorShellInboundHandler.h"

namespace uranus::actor {

    using std::error_code;
    using std::exception_ptr;

    /**
     * 只需处理信封时可继承此类并实现 handleEnvelope。默认仅订阅 kReceived。
     * 若扩大入站掩码，需同时重写对应回调，默认的生命周期和错误回调会直接返回。
     **/
    class ACTOR_API ActorShellInboundAdapter : public ActorShellInboundHandler {

    public:
        [[nodiscard]] int getInboundMask() const override;

        void actorShellActive(ActorShellHandlerContext *ctx) override;
        void actorShellInactive(ActorShellHandlerContext *ctx) override;

        void handleErrorCode(ActorShellHandlerContext *ctx, error_code ec) override;
        void caughtException(ActorShellHandlerContext *ctx, exception_ptr ex) noexcept override;

        void handleBeginProcess(ActorShellHandlerContext *ctx) override;
        void handleAfterProcess(ActorShellHandlerContext *ctx) override;

        void handleDispose(ActorShellHandlerContext *ctx, Envelope &&evl) override;
    };
}
