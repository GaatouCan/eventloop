#include "actor/AbstractActorShell.h"
#include "actor/BaseActor.h"
#include "actor/GameWorld.h"

#include <spdlog/spdlog.h>

namespace uranus::actor {

    using std::memory_order_relaxed;
    using std::memory_order_acquire;
    using std::memory_order_release;
    using std::memory_order_acq_rel;

    static constexpr auto kActorRepeatedTick = 30;

    AbstractActorShell::AbstractActorShell(GameWorld *world, const ExecutorID &eid)
        : DefaultExecutor(world, eid) {
        DefaultExecutor::onTimeout(&Envelope::fromTimeout);
        DefaultExecutor::onRepeatedTick(&Envelope::fromRepeate);
    }

    AbstractActorShell::~AbstractActorShell() {
    }

    void AbstractActorShell::initialActor(ActorHandle &&handle) {
        handle_ = std::move(handle);
    }

    GameWorld *AbstractActorShell::getWorld() const {
        return dynamic_cast<GameWorld *>(eventloop());
    }

    ServerModule *AbstractActorShell::getModule(const string &name) const {
        if (const auto *world = dynamic_cast<const GameWorld *>(eventloop())) {
            return world->getModule(name);
        }
        return nullptr;
    }

    BaseActor *AbstractActorShell::getActor() const {
        return handle_.get();
    }

    ActorShellPipeline *AbstractActorShell::pipeline() const {
        return pipeline_.get();
    }

    void AbstractActorShell::start() {
        if (getActor()->enableTick_) {
            setRepeatedTick(kActorRepeatedTick);
        }

        DefaultExecutor::start();
        pipeline_->fireShellActive();
    }

    void AbstractActorShell::pushEnvelope(Envelope &&evl) {
        this->execute(std::move(evl));
    }

    void AbstractActorShell::runInThread(Runnable &&func) {
        this->execute(Envelope::fromRunnable(std::move(func)));
    }

    void AbstractActorShell::sendPackage(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        pipeline_->sendPackage(flag, target, std::move(pkg));
    }

    void AbstractActorShell::sendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        pipeline_->sendRequest(flag, target, sess, std::move(pkg));
    }

    void AbstractActorShell::sendResponse(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        pipeline_->sendResponse(flag, target, sess, std::move(pkg));
    }

    void AbstractActorShell::dispose() {
        DefaultExecutor::dispose();
        pipeline_->fireShellInactive();
    }

    void AbstractActorShell::handleExecutable(Envelope &&evl) noexcept {
        // Runnable直接执行 不进入pipeline调用链
        if (evl.type == EnvelopeType::kRunnable) {
            if (auto *runnable = std::get_if<Runnable>(&evl.payload)) {
                std::invoke(*runnable);
            }
            return;
        }
        pipeline_->fireEnvelope(std::move(evl));
    }

    void AbstractActorShell::disposeExecutable(Envelope &&evl) noexcept {
        // TODO
    }
}
