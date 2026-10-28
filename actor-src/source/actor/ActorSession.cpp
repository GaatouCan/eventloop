#include "actor/ActorSession.h"

namespace uranus::actor {
    ActorSession::ActorSession(CoroutineActorShell *shell)
        : shell_(shell) {
    }

    ActorSession::~ActorSession() {
        Cancel();
    }

    ActorSession::CallAwaitable ActorSession::RemoteCall(const int flag, const int64_t target, PackageUnique &&pkg) {
        return CallAwaitable(
            shell_, this,
            [shell = shell_, flag, target, pkg = std::move(pkg)](const int64_t id) mutable {
                shell->SendRequest(flag, target, id, std::move(pkg));
            },
            [](Envelope &&evl) -> CallAwaitable::ResultType {
                return { std::move(evl.package), std::error_code{} };
            }
        );
    }

    size_t ActorSession::Cancel() {
        return shell_->CancelCoroutine(this, std::make_error_code(std::errc::operation_canceled));
    }
}
