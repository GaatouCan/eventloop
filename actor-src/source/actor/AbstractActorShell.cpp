#include "actor/AbstractActorShell.h"
#include "actor/GameWorld.h"

namespace uranus::actor {
    AbstractActorShell::AbstractActorShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id)
        : DefaultExecutor(loop, id) {
    }

    AbstractActorShell::~AbstractActorShell() {
    }

    BaseActor *AbstractActorShell::GetActor() const {
        return handle_.get();
    }

    void AbstractActorShell::SetUpActor(ActorHandle &&actor) {
        handle_ = std::move(actor);
    }

    GameWorld *AbstractActorShell::GetWorld() const {
        return dynamic_cast<GameWorld *>(this->GetEventLoop());
    }

    ActorShellPipeline *AbstractActorShell::GetPipeline() const {
        return pipeline_.get();
    }
}
