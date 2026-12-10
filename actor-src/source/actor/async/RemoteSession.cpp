#include "actor/async/RemoteSession.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {

    using std::error_code;

    namespace detail {
        BaseRemoteSession::BaseRemoteSession(AsyncActorShell *shell)
            : shell_(shell),
              id_(-1) {
        }

        BaseRemoteSession::~BaseRemoteSession() {
            cancel();
        }

        void BaseRemoteSession::cancel() {
            // if (id_ < 0)
            //     return;
            //
            // auto *temp = shell_->findAsyncOperate(id_);
            // id_ = -1;
            //
            // if (temp == nullptr)
            //     return;
            //
            // auto *op = dynamic_cast<BaseRemoteCallOperate *>(temp);
            // if (op == nullptr)
            //     return;
            //
            // op->sess_ = nullptr;
            // op->cancel(AsyncErrorCode::kOperationCanceled);
        }

        BaseRemoteCallOperate::BaseRemoteCallOperate(BaseRemoteSession *sess)
            : sess_(sess) {
        }

        BaseRemoteCallOperate::~BaseRemoteCallOperate() {
        }

        void BaseRemoteCallOperate::operator()(PackageUnique &&pkg, const error_code ec) {
            this->dispatch(std::move(pkg), ec);
        }
    }

    RemoteSession::RemoteSession(AsyncActorShell *shell)
        : BaseRemoteSession(shell) {
    }

    RemoteSession::~RemoteSession() {
    }
}
