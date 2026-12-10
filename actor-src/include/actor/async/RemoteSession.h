#pragma once

#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/AsyncOperate.h"

#include <memory>
#include <utility>
#include <absl/cleanup/cleanup.h>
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
    }

    class ACTOR_API RemoteSession final {

        template<asio::completion_handler_for<void(PackageUnique, error_code)> >
        friend class detail::RemoteCallOperate;

    public:
        explicit RemoteSession(AsyncActorShell *shell);
        ~RemoteSession();

        DISABLE_COPY_MOVE(RemoteSession)

        template<asio::completion_token_for<void(PackageUnique, error_code)> CompletionToken>
        auto remoteCall(int flag, int64_t target, PackageUnique &&req, CompletionToken &&token) {
            auto init = [this]<asio::completion_handler_for<void(PackageUnique, error_code)> CompletionHandler>(
                CompletionHandler handler,
                const int f,
                const int64_t t,
                PackageUnique &&r
            ) {
                assert(id_ < 0);

                const auto id = shell_->createAsyncOpearte<detail::RemoteCallOperate<CompletionHandler>>(this, std::move(handler));
                if (id < 0)
                    throw std::runtime_error("Failed to allocate async operate ident");

                id_ = id;
                if (const auto ec = shell_->sendRequest(f, t, id, std::move(r))) {
                    auto *shell = shell_;
                    auto *op = shell_->findAsyncOperate(id);

                    assert(op != nullptr);
                    assert(dynamic_cast<detail::BaseRemoteCallOperate *>(op));

                    absl::Cleanup release = [shell, id] {
                        shell->releaseAsyncOperate(id);
                    };
                    op->cancel(ec);

                    return;
                }

                shell_->expiresAfter(30 * 100, id);
            };

            return asio::async_initiate<CompletionToken, void(PackageUnique, error_code)>(init, token, flag, target, std::move(req));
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

            void cancel(const error_code ec) override {
                if (completed_)
                    return;

                cancelled_ = true;
                this->dispatch(nullptr, ec ? ec : AsyncErrorCode::kOperationCanceled);
            }

            void detach() override {
                if (auto *sess = std::exchange(sess_, nullptr); sess != nullptr) {
                    sess->id_ = -1;
                }
            }

            void dispatch(PackageUnique response, error_code ec) override {
                if (std::exchange(completed_, true))
                    return;

                detach();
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
    }
}
