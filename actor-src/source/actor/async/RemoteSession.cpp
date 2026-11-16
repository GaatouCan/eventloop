#include "actor/async/RemoteSession.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    namespace detail {
        BaseRemoteSession::BaseRemoteSession(AsyncActorShell *shell)
            : shell_(shell),
              id_(-1) {
        }

        BaseRemoteSession::~BaseRemoteSession() {
            if (id_ > 0) {
                if (auto *op = shell_->findAsyncOperate(id_)) {
                    if (auto *temp = dynamic_cast<BaseRemoteCallOperate *>(op)) {
                        temp->sess_ = nullptr;
                    }
                }
            }
        }

        BaseRemoteCallOperate::BaseRemoteCallOperate(BaseRemoteSession *sess)
            : sess_(sess) {
        }

        BaseRemoteCallOperate::~BaseRemoteCallOperate() {
        }

        void BaseRemoteCallOperate::operator()(PackageUnique &&pkg, const std::error_code ec) {
            this->dispatch(std::move(pkg), ec);
        }
    }
}
