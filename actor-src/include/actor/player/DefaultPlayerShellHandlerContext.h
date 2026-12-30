#pragma once

#include "actor/Envelope.h"
#include "actor/player/PlayerShellHandlerContext.h"

#include <pipeline/DefaultFixedHandlerContext.h>

namespace uranus::actor::player {

    using std::exception_ptr;
    using std::string;
    using std::error_code;
    using PackageUnique = Package::PackageUnique;
    using pipeline::DefaultFixedHandlerContext;
    using pipeline::AbstractPipeline;

    class ACTOR_API DefaultPlayerShellHandlerContext final : public PlayerShellHandlerContext,
                                                             public DefaultFixedHandlerContext<ActorShellHandler> {

    public:
        DefaultPlayerShellHandlerContext(AbstractPipeline<ActorShellHandler> *pipeline, size_t index, string name, ActorShellHandler *handle, HandlerDeleter del);
        ~DefaultPlayerShellHandlerContext() override;

        DefaultPlayerShellHandlerContext(DefaultPlayerShellHandlerContext &&rhs) noexcept;
        DefaultPlayerShellHandlerContext &operator=(DefaultPlayerShellHandlerContext &&rhs) noexcept;

        void firePlayerInitial(const shared_ptr<PlayerChannel> &ch, DataAsset *data) override;

        void fireShellActive() override;
        void fireShellInactive() override;

        void fireChannelRebind(const shared_ptr<PlayerChannel> &ch) override;

        void fireEnvelope(Envelope &&evl) override;
        void fireDispose(Envelope &&evl) override;

        void fireBeginProcess() override;
        void fireAfterProcess() override;

        void fireErrorCode(error_code ec) override;
        void fireException(exception_ptr ex) noexcept override;

        void sendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        error_code sendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void sendResponse(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;

        [[nodiscard]] AbstractActorShell *shell() const override;
        [[nodiscard]] PlayerShell *getPlayerShell() const override;

        [[nodiscard]] BasePlayer *getPlayer() const override;

        [[nodiscard]] GameWorld *getWorld() const override;
        [[nodiscard]] ServerModule *getModule(const string &name) const override;
    };
}
