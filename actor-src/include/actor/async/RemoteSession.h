#pragma once

#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/AsyncOperate.h"

#include <memory>
#include <utility>
#include <absl/container/flat_hash_map.h>


namespace uranus::actor::async {

    using std::unique_ptr;
    using std::make_unique;
    using absl::flat_hash_map;
    using PackageUnique = Package::PackageUnique;

    class AsyncActorShell;
    class RemoteSession;

    namespace detail {

        class BaseRemoteCallOperate;

        template<asio::completion_handler_for<void(PackageUnique, error_code)> Handler>
        class RemoteCallOperate;

        class ACTOR_API RemoteSessionService final : public execution_context::service {

        public:
            static execution_context::id id;

            explicit RemoteSessionService(execution_context &owner);
            ~RemoteSessionService() override;

            template<asio::completion_handler_for<void(PackageUnique, error_code)> Handler>
            int64_t createOperate(RemoteSession *sess, Handler &&handler);

            bool cancel(int64_t oid, error_code ec = AsyncErrorCode::kOperationCanceled) noexcept;
            bool onTimeout(int64_t oid);
            bool onResponse(int64_t oid, PackageUnique &&res, error_code ec);

        private:
            AsyncActorShell *shell() noexcept;
            void shutdown() override;

        private:
            flat_hash_map<int64_t, unique_ptr<BaseRemoteCallOperate> > operations_;
        };
    }

    class ACTOR_API RemoteSession final {

        template<asio::completion_handler_for<void(PackageUnique, error_code)> >
        friend class detail::RemoteCallOperate;

        friend class detail::RemoteSessionService;

    public:
        explicit RemoteSession(AsyncActorShell *shell);
        ~RemoteSession();

        DISABLE_COPY_MOVE(RemoteSession)

        template<asio::completion_token_for<void(PackageUnique, error_code)> CompletionToken>
        auto remoteCall(int flag, int64_t target, PackageUnique &&req, CompletionToken &&token) {
            auto init = [this](
                asio::completion_handler_for<void(PackageUnique, error_code)> auto handler,
                const int f,
                const int64_t t,
                PackageUnique &&r
            ) {
                assert(id_ < 0);

                auto &service = asio::use_service<detail::RemoteSessionService>(*shell_);
                const auto id = service.createOperate(this, std::move(handler));

                if (id < 0)
                    throw std::runtime_error("Failed to allocate async operate ident");

                // TODO
            };

            return asio::async_initiate<CompletionToken, void(PackageUnique, error_code)>(init, flag, target, std::move(req));
        }

        void cancel();

    private:
        AsyncActorShell *const shell_;
        int64_t id_;
    };

    namespace detail {
        class ACTOR_API BaseRemoteCallOperate : public AsyncOperate {

            friend class uranus::actor::async::RemoteSession;
            friend class RemoteSessionService;

        public:
            BaseRemoteCallOperate() = delete;

            explicit BaseRemoteCallOperate(RemoteSession *sess);
            ~BaseRemoteCallOperate() override;

            void operator()(PackageUnique response, error_code ec);
            virtual void dispatch(PackageUnique response, error_code ec) = 0;

        protected:
            RemoteSession *sess_;
        };

        template<asio::completion_handler_for<void(PackageUnique, error_code)> Handler>
        class RemoteCallOperate final : public BaseRemoteCallOperate {
        public:
            RemoteCallOperate(RemoteSession *sess, Handler &&handler)
                : BaseRemoteCallOperate(sess),
                  handler_(std::move(handler)),
                  cancelled_(false),
                  completed_(false) {
            }

            ~RemoteCallOperate() override = default;

            void cancel(const error_code ec) noexcept override {
                if (completed_)
                    return;

                cancelled_ = true;
                this->dispatch(nullptr, ec ? ec : AsyncErrorCode::kOperationCanceled);
            }

            void dispatch(PackageUnique response, error_code ec) override {
                if (std::exchange(completed_, true))
                    return;

                if (auto *timer = std::exchange(sess_, nullptr); timer != nullptr) {
                    timer->id_ = -1;
                }

                std::invoke(std::move(handler_), std::move(response), ec);
            }

            [[nodiscard]] bool cancelled() const noexcept override {
                return cancelled_;
            }

            [[nodiscard]] bool completed() const noexcept override {
                return completed_;
            }

        private:
            Handler handler_;

            bool cancelled_;
            bool completed_;
        };

        template<asio::completion_handler_for<void(unique_ptr<Package, common::detail::RecyclableDeleter<Package>>, error_code)> Handler>
        int64_t RemoteSessionService::createOperate(RemoteSession *sess, Handler &&handler) {
            if (shell()->isTerminated())
                return -1;

            auto op = make_unique<RemoteCallOperate<Handler> >(sess, std::move(handler));
            return shell()->acquireOperateID();
        }
    }

    // using std::error_code;
    // using PackageUnique =  Package::PackageUnique;
    //
    // namespace detail {
    //
    //     template<typename Handler>
    //     class RemoteCallOperate;
    //
    //     class ACTOR_API BaseRemoteSession {
    //
    //         template<typename>
    //         friend class RemoteCallOperate;
    //
    //     public:
    //         BaseRemoteSession() = delete;
    //
    //         explicit BaseRemoteSession(AsyncActorShell *shell);
    //         virtual ~BaseRemoteSession();
    //
    //         DISABLE_COPY_MOVE(BaseRemoteSession)
    //
    //         void cancel();
    //
    //     protected:
    //         AsyncActorShell * const shell_;
    //         int64_t id_;
    //     };
    //
    //
    //     class ACTOR_API BaseRemoteCallOperate : public AsyncOperate {
    //
    //         friend class BaseRemoteSession;
    //
    //     public:
    //         BaseRemoteCallOperate() = delete;
    //
    //         explicit BaseRemoteCallOperate(BaseRemoteSession *sess);
    //         ~BaseRemoteCallOperate() override;
    //
    //         void operator()(PackageUnique &&pkg, error_code ec);
    //         virtual void dispatch(PackageUnique &&pkg, error_code ec) = 0;
    //
    //     protected:
    //         BaseRemoteSession * sess_;
    //     };
    //
    //     template<typename Handler>
    //     class RemoteCallOperate final : public BaseRemoteCallOperate {
    //
    //     public:
    //         RemoteCallOperate(BaseRemoteSession *sess, Handler &&handler);
    //         ~RemoteCallOperate() override;
    //
    //         void cancel(error_code ec) noexcept override;
    //         void dispatch(PackageUnique &&pkg, error_code ec) override;
    //
    //         [[nodiscard]] bool cancelled() const noexcept override;
    //         [[nodiscard]] bool completed() const noexcept override;
    //
    //     private:
    //         Handler handler_;
    //
    //         bool cancelled_;
    //         bool completed_;
    //     };
    //
    //     template<typename Handler>
    //     RemoteCallOperate<Handler>::RemoteCallOperate(BaseRemoteSession *sess, Handler &&handler)
    //         : BaseRemoteCallOperate(sess),
    //           handler_(std::move(handler)),
    //           cancelled_(false),
    //           completed_(false) {
    //     }
    //
    //     template<typename Handler>
    //     RemoteCallOperate<Handler>::~RemoteCallOperate() {
    //     }
    //
    //     template<typename Handler>
    //     void RemoteCallOperate<Handler>::cancel(const error_code ec) noexcept {
    //         if (completed_)
    //             return;
    //
    //         cancelled_ = true;
    //         this->dispatch(nullptr, ec ? ec : AsyncErrorCode::kOperationCanceled);
    //     }
    //
    //     template<typename Handler>
    //     void RemoteCallOperate<Handler>::dispatch(PackageUnique &&pkg, error_code ec) {
    //         if (std::exchange(completed_, true))
    //             return;
    //
    //         if (auto *sess = std::exchange(sess_, nullptr); sess != nullptr) {
    //             sess->id_ = -1;
    //         }
    //
    //         std::invoke(std::move(handler_), std::move(pkg), ec);
    //     }
    //
    //     template<typename Handler>
    //     bool RemoteCallOperate<Handler>::cancelled() const noexcept {
    //         return cancelled_;
    //     }
    //
    //     template<typename Handler>
    //     bool RemoteCallOperate<Handler>::completed() const noexcept {
    //         return completed_;
    //     }
    // }
    //
    // class ACTOR_API RemoteSession final : public detail::BaseRemoteSession {
    //
    // public:
    //     explicit RemoteSession(AsyncActorShell *shell);
    //     ~RemoteSession() override;
    //
    //     // inline auto asyncRemoteCall(int flag, int64_t target, PackageUnique &&pkg) {
    //     //     auto init = [this](CompletionHandler<PackageUnique, error_code> handle, int f, int64_t t, PackageUnique &&req) {
    //     //         assert(id_ < 0);
    //     //         const auto id = shell_->createAsyncOpearte<detail::RemoteCallOperate<decltype(handle)>>(this, std::move(handle));
    //     //         if (id < 0) {
    //     //             throw std::runtime_error("Failed to create RemoteCallOperate");
    //     //         }
    //     //
    //     //         id_ = id;
    //     //
    //     //         if (const auto ec = shell_->sendRequest(f, t, id, std::move(req))) {
    //     //             auto *shell = shell_;
    //     //             auto *op = shell_->findAsyncOperate(id);
    //     //
    //     //             assert(op != nullptr);
    //     //             assert(dynamic_cast<detail::BaseRemoteCallOperate *>(op));
    //     //
    //     //             op->cancel(ec);
    //     //             shell->releaseAsyncOperate(id);
    //     //
    //     //             return;
    //     //         }
    //     //
    //     //         shell_->expiresAfter(30 * 100, id);
    //     //     };
    //     //
    //     //     return asyncInitiate<PackageUnique, error_code>(std::move(init), flag, target, std::move(pkg));
    //     // }
    // };
}
