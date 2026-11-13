#include "actor/async/RemoteSession.h"

namespace uranus::actor::async {
    namespace detail {
        BaseRemoteSession::BaseRemoteSession(AsyncActorShell *shell)
            : shell_(shell),
              id_(-1) {
        }

        BaseRemoteSession::~BaseRemoteSession() {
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
