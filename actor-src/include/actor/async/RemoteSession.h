#pragma once

#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/AsyncOperate.h"

namespace uranus::actor::async {

    using PackageUnique = Package::PackageUnique;

    namespace detail {

        class BaseRemoteCallOperate;

        template<asio::completion_handler_for<void(error_code, PackageUnique)> Handler>
        class RemoteCallOperate;

        class ACTOR_API BaseRemoteSession {

            template<asio::completion_handler_for<void(error_code, PackageUnique)> >
            friend class RemoteCallOperate;

        public:
            BaseRemoteSession() = delete;

            explicit BaseRemoteSession(AsyncActorShell *shell);
            virtual ~BaseRemoteSession();

            DISABLE_COPY_MOVE(BaseRemoteSession)

            void cancel();

        protected:
            AsyncActorShell *const shell_;
            int64_t id_;
        };

        /***********************************************************************
         * RemoteSession 的请求操作基类，供入站处理器按会话 ID 找到对应的完成逻辑。
         * 响应和超时共用同一 ID，先到者完成操作，后到者触发 ID 回收。
         **********************************************************************/
        class ACTOR_API BaseRemoteCallOperate : public AsyncOperate {

            friend class BaseRemoteSession;

        public:
            BaseRemoteCallOperate() = delete;

            explicit BaseRemoteCallOperate(BaseRemoteSession *sess);
            ~BaseRemoteCallOperate() override;

            void operator()(error_code ec, PackageUnique response);

            // 将响应所有权或失败错误码交给完成回调。先标记完成并分离会话，
            // 确保取消后再收到响应或超时也不会重复调用。
            virtual void dispatch(error_code ec, PackageUnique response) = 0;

        protected:
            BaseRemoteSession *sess_;
        };

        template<asio::completion_handler_for<void(error_code, PackageUnique)> Handler>
        class RemoteCallOperate final : public BaseRemoteCallOperate {
        public:
            RemoteCallOperate(BaseRemoteSession *sess, Handler &&handler)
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
                this->dispatch(ec ? ec : AsyncErrorCode::kOperationCanceled, nullptr);
            }

            void detach() override {
                if (auto *sess = std::exchange(sess_, nullptr); sess != nullptr) {
                    sess->id_ = -1;
                }
            }

            void dispatch(error_code ec, PackageUnique response) override {
                if (std::exchange(completed_, true))
                    return;

                detach();
                std::invoke(std::move(handler_), ec, std::move(response));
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

    template<typename Executor = AsyncActorShell::ExecutorAdapter>
    class RemoteSession final : public detail::BaseRemoteSession {

    public:
        using executor_type = Executor;

        template <typename Other>
        struct rebind_executor
        {
            using other = RemoteSession<Other>;
        };

        explicit RemoteSession(AsyncActorShell *shell)
            : BaseRemoteSession(shell) {

        }

        ~RemoteSession() override {

        }

        DISABLE_COPY_MOVE(RemoteSession)

        [[nodiscard]] executor_type get_executor() const noexcept {
            return executor_type{shell_->get_executor()};
        }

        template<asio::completion_token_for<void(error_code, PackageUnique)> CompletionToken = asio::default_completion_token_t<executor_type>>
        auto remoteCall(int flag, int64_t target, PackageUnique &&req, CompletionToken &&token = asio::default_completion_token_t<executor_type>{}) {
            auto init = [this]<asio::completion_handler_for<void(error_code, PackageUnique)> CompletionHandler>(
                CompletionHandler handler,
                const int f,
                const int64_t t,
                PackageUnique &&r
            ) {
                assert(id_ < 0);

                const auto id = shell_->createAsyncOperate<detail::RemoteCallOperate<CompletionHandler>>(this, std::move(handler));
                if (id < 0)
                    throw std::runtime_error("Failed to allocate async operate ident");

                id_ = id;
                if (const auto ec = shell_->sendRequest(f, t, id, std::move(r))) {
                    auto *shell = shell_;
                    auto *op = shell_->findAsyncOperate(id);

                    assert(op != nullptr);
                    assert(dynamic_cast<detail::BaseRemoteCallOperate *>(op));

                    op->cancel(ec);
                    shell->releaseAsyncOperate(id);

                    return;
                }

                shell_->expiresAfter(30 * 100, id);
            };

            return asio::async_initiate<CompletionToken, void(error_code, PackageUnique)>(init, token, flag, target, std::move(req));
        }
    };
}
