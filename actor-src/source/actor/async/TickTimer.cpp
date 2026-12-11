#include "actor/async/TickTimer.h"

namespace uranus::actor::async::detail {
    BaseTickTimer::BaseTickTimer(AsyncActorShell *shell)
        : shell_(shell),
          id_(-1) {
    }

    BaseTickTimer::~BaseTickTimer() {
        cancel();
    }

    void BaseTickTimer::cancel() {
        if (id_ < 0)
            return;

        auto *temp = shell_->findAsyncOperate(id_);
        id_ = -1;

        if (temp == nullptr)
            return;

        auto *op = dynamic_cast<detail::BaseAsyncWaitOperate *>(temp);
        if (op == nullptr)
            return;

        op->timer_ = nullptr;
        op->cancel(AsyncErrorCode::kOperationCanceled);
    }

    BaseAsyncWaitOperate::BaseAsyncWaitOperate(BaseTickTimer *timer)
        : timer_(timer) {
    }

    BaseAsyncWaitOperate::~BaseAsyncWaitOperate() {
    }

    void BaseAsyncWaitOperate::operator()(const error_code ec, const uint32_t tick) {
        this->dispatch(ec, tick);
    }
}
