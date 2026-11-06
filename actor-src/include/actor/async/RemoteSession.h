#pragma once

#include "actor/Package.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncObject.h"

#include <asio/any_completion_handler.hpp>
#include <asio/any_io_executor.hpp>


namespace uranus::actor::async {

    using std::error_code;
    using PackageUnique = Package::PackageUnique;

    namespace detail {

        using asio::any_completion_handler;

        class ACTOR_API BaseRemoteSession : public AsyncObject {

        public:
            BaseRemoteSession() = delete;

            explicit BaseRemoteSession(AsyncActorShell *shell);
            ~BaseRemoteSession() override;

            DISABLE_COPY_MOVE(BaseRemoteSession)

            void Can cel() override;
            void Dispatch(PackageUnique &&pkg, error_code ec = {});

        protected:
            AsyncActorShell * const shell_;

            int64_t id_;
            any_completion_handler<void(PackageUnique, error_code)> handler_;
            bool completed_;
        };
    }

    using asio::completion_token_for;
    using asio::completion_handler_for;

    template<class Executor = asio::any_io_executor>
    class RemoteSession final : public detail::BaseRemoteSession {

    public:
        using executor_type = Executor;

        template<class OtherExecutor>
        struct rebind_executor {
            using other = RemoteSession<OtherExecutor>;
        };

        explicit RemoteSession(AsyncActorShell *shell);

        [[nodiscard]] executor_type get_executor() const noexcept;

        template<completion_token_for<void(PackageUnique, error_code)> CompleteToken = asio::default_completion_token_t<executor_type>>
        auto AsyncRemoteCall(int32_t flag, int64_t target, PackageUnique &&req, CompleteToken &&token = asio::default_completion_token_t<executor_type>{});
    };

    template<class Executor>
    RemoteSession<Executor>::RemoteSession(AsyncActorShell *shell)
        : BaseRemoteSession(shell) {
    }

    template<class Executor>
    RemoteSession<Executor>::executor_type RemoteSession<Executor>::get_executor() const noexcept {
        return executor_type{shell_->get_executor()};
    }

    template<class Executor>
    template<completion_token_for<void(PackageUnique, error_code)>CompleteToken>
    auto RemoteSession<Executor>::AsyncRemoteCall(
        int32_t flag,
        int64_t target,
        PackageUnique &&req,
        CompleteToken &&token
    ) {
        auto init = [this](
            completion_handler_for<void(PackageUnique, error_code)> auto handle,
            const int32_t f,
            const int64_t t,
            PackageUnique &&r
        ) mutable {
            completed_ = false;
            handler_ = std::move(handle);
            id_ = shell_->RegisterAsyncObject(this, 2);

            if (id_ <= -1) {
                this->Dispatch(nullptr, AsyncActorShell::ErrorCode::kIdentAllocateFailed);
                return;
            }

            shell_->SendRequest(f, t, id_, std::move(r));
            shell_->ExpireAfter(5 * 100, id_);
        };

        return asio::async_initiate<CompleteToken, void(PackageUnique, error_code)>(init, token, flag, target, std::move(req));
    }
}
