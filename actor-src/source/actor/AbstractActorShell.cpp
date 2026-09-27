#include "actor/AbstractActorShell.h"

namespace uranus::actor {
    AbstractActorShell::AbstractActorShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id)
        : DefaultExecutor(loop, id){
    }

    AbstractActorShell::~AbstractActorShell() {
    }

    ActorShellPipeline *AbstractActorShell::GetPipeline() const {
        return pipeline_.get();
    }
}
