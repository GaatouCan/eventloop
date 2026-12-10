#pragma once

#include "actor/Package.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/AsyncOperate.h"

#include <functional>
#include <utility>


namespace uranus::actor::async {

    class AsyncActorShell;

    using std::error_code;
    using PackageUnique =  Package::PackageUnique;

    namespace detail {

        template<typename Handler>
        class RemoteCallOperate;

        class ACTOR_API BaseRemoteSession {

            template<typename>
            friend class RemoteCallOperate;

        public:
            BaseRemoteSession() = delete;

            explicit BaseRemoteSession(AsyncActorShell *shell);
            virtual ~BaseRemoteSession();

            DISABLE_COPY_MOVE(BaseRemoteSession)

            void cancel();

        protected:
            AsyncActorShell * const shell_;
            int64_t id_;
        };


        class ACTOR_API BaseRemoteCallOperate : public AsyncOperate {

            friend class BaseRemoteSession;

        public:
            BaseRemoteCallOperate() = delete;

            explicit BaseRemoteCallOperate(BaseRemoteSession *sess);
            ~BaseRemoteCallOperate() override;

            void operator()(PackageUnique &&pkg, error_code ec);
            virtual void dispatch(PackageUnique &&pkg, error_code ec) = 0;

        protected:
            BaseRemoteSession * sess_;
        };

        template<typename Handler>
        class RemoteCallOperate final : public BaseRemoteCallOperate {

        public:
            RemoteCallOperate(BaseRemoteSession *sess, Handler &&handler);
            ~RemoteCallOperate() override;

            void cancel(error_code ec) noexcept override;
            void dispatch(PackageUnique &&pkg, error_code ec) override;

            [[nodiscard]] bool cancelled() const noexcept override;
            [[nodiscard]] bool completed() const noexcept override;

        private:
            Handler handler_;

            bool cancelled_;
            bool completed_;
        };

        template<typename Handler>
        RemoteCallOperate<Handler>::RemoteCallOperate(BaseRemoteSession *sess, Handler &&handler)
            : BaseRemoteCallOperate(sess),
              handler_(std::move(handler)),
              cancelled_(false),
              completed_(false) {
        }

        template<typename Handler>
        RemoteCallOperate<Handler>::~RemoteCallOperate() {
        }

        template<typename Handler>
        void RemoteCallOperate<Handler>::cancel(const error_code ec) noexcept {
            if (completed_)
                return;

            cancelled_ = true;
            this->dispatch(nullptr, ec ? ec : AsyncErrorCode::kOperationCanceled);
        }

        template<typename Handler>
        void RemoteCallOperate<Handler>::dispatch(PackageUnique &&pkg, error_code ec) {
            if (std::exchange(completed_, true))
                return;

            if (auto *sess = std::exchange(sess_, nullptr); sess != nullptr) {
                sess->id_ = -1;
            }

            std::invoke(std::move(handler_), std::move(pkg), ec);
        }

        template<typename Handler>
        bool RemoteCallOperate<Handler>::cancelled() const noexcept {
            return cancelled_;
        }

        template<typename Handler>
        bool RemoteCallOperate<Handler>::completed() const noexcept {
            return completed_;
        }
    }
    
    class ACTOR_API RemoteSession final : public detail::BaseRemoteSession {

    public:
        explicit RemoteSession(AsyncActorShell *shell);
        ~RemoteSession() override;

        // inline auto asyncRemoteCall(int flag, int64_t target, PackageUnique &&pkg) {
        //     auto init = [this](CompletionHandler<PackageUnique, error_code> handle, int f, int64_t t, PackageUnique &&req) {
        //         assert(id_ < 0);
        //         const auto id = shell_->createAsyncOpearte<detail::RemoteCallOperate<decltype(handle)>>(this, std::move(handle));
        //         if (id < 0) {
        //             throw std::runtime_error("Failed to create RemoteCallOperate");
        //         }
        //
        //         id_ = id;
        //
        //         if (const auto ec = shell_->sendRequest(f, t, id, std::move(req))) {
        //             auto *shell = shell_;
        //             auto *op = shell_->findAsyncOperate(id);
        //
        //             assert(op != nullptr);
        //             assert(dynamic_cast<detail::BaseRemoteCallOperate *>(op));
        //
        //             op->cancel(ec);
        //             shell->releaseAsyncOperate(id);
        //
        //             return;
        //         }
        //
        //         shell_->expiresAfter(30 * 100, id);
        //     };
        //
        //     return asyncInitiate<PackageUnique, error_code>(std::move(init), flag, target, std::move(pkg));
        // }
    };
}
