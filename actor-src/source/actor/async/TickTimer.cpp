#include "actor/async/TickTimer.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    namespace detail {
        BaseTickTimer::BaseTickTimer(AsyncActorShell *shell)
            : shell_(shell),
              id_(-1) {
        }

        BaseTickTimer::~BaseTickTimer() {
            cancel();
        }

        void BaseTickTimer::cancel() {
            // if (id_ < 0)
            //     return;
            //
            // auto *temp = shell_->findAsyncOperate(id_);
            // id_ = -1;
            //
            // if (temp == nullptr)
            //     return;
            //
            // auto *op = dynamic_cast<BaseAsyncWaitOperate *>(temp);
            // if (op == nullptr)
            //     return;
            //
            // op->timer_ = nullptr;
            // op->cancel(AsyncErrorCode::kOperationCanceled);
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

    TickTimer::TickTimer(AsyncActorShell *shell)
        : BaseTickTimer(shell) {
    }

    TickTimer::~TickTimer() {
    }
}
