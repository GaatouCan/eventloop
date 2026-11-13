#include "actor/async/TickTimer.h"

namespace uranus::actor::async {
    namespace detail {
        BaseTickTimer::BaseTickTimer(AsyncActorShell *shell)
            : shell_(shell),
              id_(-1) {
        }

        BaseTickTimer::~BaseTickTimer() {
        }

        BaseAsyncWaitOperate::BaseAsyncWaitOperate(BaseTickTimer *timer)
            : timer_(timer) {
        }

        BaseAsyncWaitOperate::~BaseAsyncWaitOperate() {
        }

        void BaseAsyncWaitOperate::operator()(const uint32_t tick, const error_code ec) {
            this->dispatch(tick, ec);
        }
    }
}
