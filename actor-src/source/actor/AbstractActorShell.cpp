#include "actor/AbstractActorShell.h"
#include "actor/GameWorld.h"

namespace uranus::actor {
    AbstractActorShell::AbstractActorShell(GameWorld *world)
        : DefaultExecutor(world) {
        DefaultExecutor::OnTimeout(Envelope::FromTimeout);
    }

    AbstractActorShell::~AbstractActorShell() = default;

    BaseActor *AbstractActorShell::GetActor() const {
        return handle_.get();
    }

    ActorShellPipeline *AbstractActorShell::GetPipeline() const {
        return pipeline_.get();
    }

    GameWorld *AbstractActorShell::GetWorld() const {
        return dynamic_cast<GameWorld *>(this->GetEventLoop());
    }

    ServerModule *AbstractActorShell::GetModule(const string &name) const {
        if (const auto *world = dynamic_cast<GameWorld *>(this->GetEventLoop())) {
            return world->GetModule(name);
        }
        return nullptr;
    }

    void AbstractActorShell::SendPackage(const int flag, const int64_t target, PackageUnique &&pkg) {
        pipeline_->SendPackage(flag, target, std::move(pkg));
    }

    void AbstractActorShell::SendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        pipeline_->SendRequest(flag, target, sess, std::move(pkg));
    }

    void AbstractActorShell::SendResponse(
        const int flag,
        const int64_t target,
        const int64_t sess,
        const uint32_t tick,
        PackageUnique &&pkg
    ) {
        pipeline_->SendResponse(flag, target, sess, tick, std::move(pkg));
    }

    void AbstractActorShell::PushRunnable(Runnable &&func) {
        auto evl = Envelope::FromRunnable(std::move(func));
        PushEnvelope(std::move(evl));
    }

    void AbstractActorShell::InitialActor(ActorHandle &&actor) {
        handle_ = std::move(actor);
    }

    void AbstractActorShell::Start() {
        pipeline_->FireShellActive();
        DefaultExecutor::Start();
    }

    void AbstractActorShell::Dispose() {
        DefaultExecutor::Dispose();
        pipeline_->FireShellInactive();
    }

    void AbstractActorShell::HandleExecutable(Envelope &&evl) {
        pipeline_->FireEnvelope(std::move(evl));
    }
}
