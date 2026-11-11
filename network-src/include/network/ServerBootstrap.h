#pragma once

#include "ServerChannelAdapter.h"

#include <thread>
#include <absl/functional/any_invocable.h>


namespace uranus::network {

    using std::shared_ptr;
    using std::vector;
    using std::thread;
    using std::jthread;
    using std::string;
    using asio::awaitable;
    using absl::AnyInvocable;

    class BaseChannel;

    class NETWORK_API ServerBootstrap final {

        using AcceptCallback = AnyInvocable<shared_ptr<BaseChannel>(TcpSocket &&)>;
        using ExceptionCallback = AnyInvocable<void(std::exception &e)>;
        using ErrorCodeCallback = AnyInvocable<void(std::error_code)>;

    public:
        ServerBootstrap();
        ~ServerBootstrap();

        DISABLE_COPY_MOVE(ServerBootstrap)

#ifdef URANUS_SSL
        void useCertificateChainFile(const string &filename);
        void usePrivateKeyFile(const string &filename);
#endif

        asio::io_context &getIOContext() { return ctx_; }

        void run(uint16_t port, unsigned int threads = thread::hardware_concurrency());
        void start(uint16_t port, unsigned int threads = thread::hardware_concurrency());
        void shutdownGracefully();

        void onAccept(AcceptCallback &&cb) { acceptCallback_ = std::move(cb); }

        template<class T, class Fn, class ... Args>
        requires std::derived_from<T, ServerChannelAdapter<typename T::Type>> && std::invocable<Fn, T&>
        void acceptChannel(Fn &&func, Args &&...args);

        void handleErrorCode(ErrorCodeCallback &&cb) { errorCodeCallback_ = std::move(cb); }
        void handleException(ExceptionCallback &&cb) { exceptionCallback_ = std::move(cb); }

    private:
        awaitable<void> waitForChannel(uint16_t port);

    private:
        asio::io_context ctx_;
        asio::executor_work_guard<asio::io_context::executor_type> guard_;
#ifdef URANUS_SSL
        asio::ssl::context sslContext_;
#endif
        default_token::as_default_on_t<asio::ip::tcp::acceptor> acceptor_;

        vector<jthread> pool_;

        AcceptCallback acceptCallback_;
        ErrorCodeCallback errorCodeCallback_;
        ExceptionCallback exceptionCallback_;
    };

    template<class T, class Fn, class ... Args>
    requires std::derived_from<T, ServerChannelAdapter<typename T::Type>> && std::invocable<Fn, T &>
    void ServerBootstrap::acceptChannel(Fn &&func, Args &&...args) {
        this->onAccept([func = std::forward<Fn>(func), ...args = std::forward<Args>(args)](TcpSocket &&socket) mutable  {
            auto ch = std::make_shared<T>(std::move(socket), std::forward<Args>(args)...);
            std::invoke(func, *ch);
            return ch;
        });
    }
}
