#include "actor/async/RemoteSession.h"

#include <asio/bind_allocator.hpp>
#include <asio/dispatch.hpp>
#include <asio/executor_work_guard.hpp>

namespace uranus::actor::async::detail {
    // BaseRemoteSession::BaseRemoteSession(AsyncActorShell *shell)
    //     : shell_(shell),
    //       id_(-1),
    //       completed_(false) {
    // }
    //
    // BaseRemoteSession::~BaseRemoteSession() {
    //     // if (id_ > 0) {
    //     //     shell_->TakeAsyncObject(id_, 0);
    //     // }
    // }
    //
    // void BaseRemoteSession::Cancel() {
    //     if (completed_ || !handler_)
    //         return;
    //
    //     shell_->TakeAsyncObject(id_, 0);
    //     Dispatch(nullptr, AsyncActorShell::ErrorCode::kOperationCanceled);
    // }
    //
    // void BaseRemoteSession::Dispatch(PackageUnique &&pkg, error_code ec) {
    //     if (completed_ || !handler_)
    //         return;
    //
    //     const auto work = asio::make_work_guard(handler_);
    //     const auto alloc = asio::get_associated_allocator(handler_, asio::recycling_allocator<void>());
    //
    //     completed_ = true;
    //     asio::dispatch(
    //         work.get_executor(),
    //         asio::bind_allocator(
    //             alloc,
    //             [handler = std::move(handler_), pkg = std::move(pkg), ec = ec]() mutable {
    //                 std::move(handler)(std::move(pkg), ec);
    //             }
    //         )
    //     );
    // }
    BaseRemoteSession::BaseRemoteSession(AsyncActorShell *shell)
        : shell_(shell),
          id_(-1) {
    }

    BaseRemoteSession::~BaseRemoteSession() {
    }

    BaseRemoteSessionOperate::BaseRemoteSessionOperate(BaseRemoteSession *sess)
        : sess_(sess) {
    }

    BaseRemoteSessionOperate::~BaseRemoteSessionOperate() {
    }
}
