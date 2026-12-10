#include "actor/async/RemoteSession.h"
#include "actor/async/AsyncActorShell.h"

#include <exception>

namespace uranus::actor::async {
    namespace detail {
        BaseRemoteCallOperate::BaseRemoteCallOperate(RemoteSession *sess)
            : sess_(sess) {
        }

        BaseRemoteCallOperate::~BaseRemoteCallOperate() {
        }

        void BaseRemoteCallOperate::operator()(PackageUnique response, const error_code ec) {
            this->dispatch(std::move(response), ec);
        }
    }

    RemoteSession::RemoteSession(AsyncActorShell *shell)
        : shell_(shell),
          id_(-1) {
    }

    RemoteSession::~RemoteSession() {
        try {
            cancel();
        } catch (...) {
            if (auto *pipeline = shell_->pipeline(); pipeline != nullptr) {
                pipeline->fireException(std::current_exception());
            }
        }
    }

    void RemoteSession::cancel() {
        if (id_ < 0)
            return;

        auto *temp = shell_->findAsyncOperate(id_);
        id_ = -1;

        if (temp == nullptr)
            return;

        auto *op = dynamic_cast<detail::BaseRemoteCallOperate *>(temp);
        if (op == nullptr)
            return;

        op->sess_ = nullptr;
        op->cancel(AsyncErrorCode::kOperationCanceled);
    }
}
