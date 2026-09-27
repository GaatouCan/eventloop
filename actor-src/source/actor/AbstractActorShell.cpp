#include "actor/AbstractActorShell.h"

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

    ActorShellPipeline *AbstractActorShell::GetPipeline() const {
        return pipeline_.get();
    }
}
