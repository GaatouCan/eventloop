#include "actor/DefaultActorShellPipeline.h"

namespace uranus::actor {
    DefaultActorShellPipeline::DefaultActorShellPipeline(AbstractActorShell *shell)
        : shell_(shell) {
    }

    DefaultActorShellPipeline::~DefaultActorShellPipeline() = default;

    void DefaultActorShellPipeline::FireShellActive() {
    }

    void DefaultActorShellPipeline::FireShellInactive() {
    }

    void DefaultActorShellPipeline::FireEnvelope(Envelope &&evl) {
    }

    void DefaultActorShellPipeline::FireExceptionCaught(const exception &e) {
    }

    void DefaultActorShellPipeline::SendPackage(int flag, int64_t target, PackageUnique &&pkg) {
    }

    AbstractActorShell *DefaultActorShellPipeline::GetActorShell() const {
        return shell_;
    }
}
