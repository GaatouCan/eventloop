#include "actor/async/TickTimer.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    namespace detail {
        BaseTickTimer::BaseTickTimer(AsyncActorShell *shell)
            : shell_(shell),
              id_(-1) {
        }

        BaseTickTimer::~BaseTickTimer() {
            if (id_ > 0) {
                if (auto *op = shell_->findAsyncOperate(id_)) {
                    if (auto *temp = dynamic_cast<BaseAsyncWaitOperate *>(op)) {
                        temp->timer_ = nullptr;
                    }
                }
            }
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
