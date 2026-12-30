#include "actor/AbstractActorShell.h"
#include "actor/BaseActor.h"
#include "actor/GameWorld.h"

#include <spdlog/spdlog.h>

namespace uranus::actor {

    using std::error_code;

    using std::memory_order_relaxed;
    using std::memory_order_acquire;
    using std::memory_order_release;
    using std::memory_order_acq_rel;

    static constexpr auto kActorRepeatedTick = 30;

    AbstractActorShell::AbstractActorShell(GameWorld *world, const ExecutorID &eid)
        : DefaultExecutor(world, eid) {
        DefaultExecutor::onTimeout(&Envelope::fromTimeout);
        DefaultExecutor::onRepeatedTick(&Envelope::fromRepeated);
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

    BaseActor *AbstractActorShell::getActor() const noexcept {
        return handle_.get();
    }

    ActorShellPipeline *AbstractActorShell::pipeline() const noexcept {
        return pipeline_.get();
    }

    void AbstractActorShell::start() {
        if (getActor()->enableTick_) {
            setRepeatedTick(kActorRepeatedTick);
        }

        SPDLOG_INFO("Starting actor shell alias executor[{}-{}]", id().loop, id().index);
        DefaultExecutor::start();

        try {
            pipeline_->fireShellActive();
        } catch (...) {
            pipeline_->fireException(std::current_exception());
        }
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

    error_code AbstractActorShell::sendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        return pipeline_->sendRequest(flag, target, sess, std::move(pkg));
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
        SPDLOG_INFO("Dispose actor shell alias executor[{}-{}]", id().loop, id().index);
        DefaultExecutor::dispose();

        try {
            pipeline_->fireShellInactive();
        } catch (...) {
            pipeline_->fireException(std::current_exception());
        }
    }

    void AbstractActorShell::beginProcess() {
        try {
            pipeline_->fireBeginProcess();
        } catch (...) {
            pipeline_->fireException(std::current_exception());
        }
    }

    void AbstractActorShell::afterProcess() {
        try {
            pipeline_->fireAfterProcess();
        } catch (...) {
            pipeline_->fireException(std::current_exception());
        }
    }

    void AbstractActorShell::handleExecutable(Envelope &&evl) noexcept {
        try {
            pipeline_->fireEnvelope(std::move(evl));
        } catch (...) {
            pipeline_->fireException(std::current_exception());
        }
    }

    void AbstractActorShell::disposeExecutable(Envelope &&evl) noexcept {
        try {
            pipeline_->fireDispose(std::move(evl));
        } catch (...) {
            pipeline_->fireException(std::current_exception());
        }
    }
}
