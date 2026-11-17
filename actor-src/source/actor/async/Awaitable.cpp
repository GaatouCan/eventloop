#include "actor/async/Awaitable.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    namespace detail {
        BasePromise::BasePromise()
            : shell_(nullptr),
              id_(-1),
              continuation_(std::noop_coroutine()) {
        }

        suspend_always BasePromise::initial_suspend() noexcept {
            return {};
        }

        void BasePromise::await_complete() {
            if (id_ > 0 && shell_ != nullptr) {
                shell_->runInThread([shell = shell_, id = id_] {
                    shell->onCoroutineCompleted(id);
                });
            }
        }

        // void BasePromise::unhandled_exception() noexcept {
        //     exception_ = std::current_exception();
        // }
    }
}
