#include "../../../include/actor/coro/ActorTimer.h"

namespace uranus::actor {
    ActorTimer::ActorTimer(CoroutineActorShell *shell)
        : shell_(shell) {
    }

    ActorTimer::~ActorTimer() {
        Cancel();
    }

    ActorTimer::WaitAwaitable ActorTimer::AsyncWait(const int64_t tick) {
        return WaitAwaitable(
            shell_, this,
            [shell = shell_, tick](const int64_t id) {
                shell->ExpireAfter(tick, id);
            },
            [](Envelope &&evl) -> WaitAwaitable::ResultType {
                return { static_cast<uint32_t>(evl.extend), std::error_code{} };
            }
        );
    }

    ActorTimer::WaitAwaitable ActorTimer::AsyncWaitUntil(const int64_t tick) {
        return WaitAwaitable(
            shell_, this,
            [shell = shell_, tick](const int64_t id) {
                shell->ExpireAt(tick, id);
            },
            [](Envelope &&evl) -> WaitAwaitable::ResultType {
                return { static_cast<uint32_t>(evl.extend), std::error_code{} };
            }
        );
    }

    size_t ActorTimer::Cancel() {
        return shell_->CancelCoroutine(this, std::make_error_code(std::errc::operation_canceled));
    }
}
