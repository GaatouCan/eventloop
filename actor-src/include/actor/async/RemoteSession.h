#pragma once

#include "actor/Package.h"
#include "actor/async/AsyncActorShell.h"

#include <asio/any_io_executor.hpp>

namespace uranus::actor::async {

    using std::error_code;
    using PackageUnique = Package::PackageUnique;

    namespace detail {

        constexpr static unsigned int kRemoteSessionTimeoutTick = 30 * 100; // 30 seconds

        template<class Handler>
        class RemoteSessionOperate;

        class ACTOR_API BaseRemoteSession {

            template<class>
            friend class RemoteSessionOperate;

        public:
            explicit BaseRemoteSession(AsyncActorShell *shell);
            virtual ~BaseRemoteSession();

            DISABLE_COPY_MOVE(BaseRemoteSession)

        protected:
            AsyncActorShell *const shell_;
            int64_t id_;
        };

        class ACTOR_API BaseRemoteSessionOperate : public AsyncOperate {

        public:
            explicit BaseRemoteSessionOperate(BaseRemoteSession *sess);
            ~BaseRemoteSessionOperate() override;

            virtual void Dispatch(PackageUnique &&pkg, error_code ec) = 0;

        protected:
            BaseRemoteSession *sess_;
        };

        template<class Handler>
        class RemoteSessionOperate final : public BaseRemoteSessionOperate {

        public:
            RemoteSessionOperate(BaseRemoteSession *sess, Handler &&handler);
            ~RemoteSessionOperate() override;

            void Cancel(error_code ec) override;
            void Dispatch(PackageUnique &&pkg, error_code ec) override;

        private:
            Handler handler_;
            bool completed_;
        };

        template<class Handler>
        RemoteSessionOperate<Handler>::RemoteSessionOperate(BaseRemoteSession *sess, Handler &&handler)
            : BaseRemoteSessionOperate(sess),
              handler_(std::move(handler)),
              completed_(false) {
        }

        template<class Handler>
        RemoteSessionOperate<Handler>::~RemoteSessionOperate() {
        }

        template<class Handler>
        void RemoteSessionOperate<Handler>::Cancel(const error_code ec) {
            this->Dispatch(nullptr, ec ? ec: AsyncActorShell::ErrorCode::kOperationCanceled);
        }

        template<class Handler>
        void RemoteSessionOperate<Handler>::Dispatch(PackageUnique &&pkg, error_code ec) {
            if (std::exchange(completed_, true))
                return;

            if (auto *sess = std::exchange(sess_, nullptr); sess != nullptr) {
                sess->id_ = -1;
            }

            std::invoke(std::move(handler_), std::move(pkg), ec);
        }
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
        ~RemoteSession() override;

        [[nodiscard]] executor_type get_executor() const noexcept;

        void Cancel();

        template<completion_token_for<void(PackageUnique, error_code)> CompleteToken = asio::default_completion_token_t<executor_type>>
        auto AsyncRemoteCall(int32_t flag, int64_t target, PackageUnique &&req, CompleteToken &&token = asio::default_completion_token_t<executor_type>{});
    };

    template<class Executor>
    RemoteSession<Executor>::RemoteSession(AsyncActorShell *shell)
        : BaseRemoteSession(shell) {
    }

    template<class Executor>
    RemoteSession<Executor>::~RemoteSession() {
        this->Cancel();
    }

    template<class Executor>
    void RemoteSession<Executor>::Cancel() {
        if (id_ > 0) {
            if (auto *op = shell_->FindOpearte(id_)) {
                op->Cancel();
            }
        }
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
        assert(id_ <= 0);
        auto init = [this](
            completion_handler_for<void(PackageUnique, error_code)> auto handle,
            const int32_t f,
            const int64_t t,
            PackageUnique &&r
        ) mutable {
            id_ = shell_->CreateOpearte<detail::RemoteSessionOperate<decltype(handle)>>(this, std::move(handle));
            shell_->SendRequest(f, t, id_, std::move(r));
            shell_->ExpiresAfter(detail::kRemoteSessionTimeoutTick, id_);
        };

        return asio::async_initiate<CompleteToken, void(PackageUnique, error_code)>(init, token, flag, target, std::move(req));
    }
}
