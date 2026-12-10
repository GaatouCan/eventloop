#include "actor/async/RemoteSession.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    namespace detail {
        execution_context::id RemoteSessionService::id{};

        RemoteSessionService::RemoteSessionService(execution_context &owner)
            : service(owner) {
        }

        RemoteSessionService::~RemoteSessionService() {
        }

        bool RemoteSessionService::cancel(int64_t oid, error_code ec) noexcept {
            // TODO
        }

        bool RemoteSessionService::onTimeout(int64_t oid) {
            // TODO
        }

        bool RemoteSessionService::onResponse(int64_t oid, PackageUnique &&res, error_code ec) {
            // TODO
        }

        AsyncActorShell *RemoteSessionService::shell() noexcept {
            return static_cast<AsyncActorShell *>(&context());
        }

        void RemoteSessionService::shutdown() {
            decltype(operations_) temp;
            std::swap(operations_, temp);

            for (const auto &op : temp | std::views::values) {
                op->sess_->id_ = -1;
                op->sess_ = nullptr;
            }

            temp.clear();
        }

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
        cancel();
    }

    void RemoteSession::cancel() {
        if (id_ < 0)
            return;

        auto &service = asio::use_service<detail::RemoteSessionService>(*shell_);
        service.cancel(id_);
    }
}
