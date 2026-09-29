#pragma once

#include "ServerChannelAdapter.h"

#include <thread>
#include <absl/functional/any_invocable.h>

namespace uranus::network {

    using std::shared_ptr;
    using std::make_shared;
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
        void UseCertificateChainFile(const string &filename);
        void UsePrivateKeyFile(const string &filename);
#endif

        IOContext &GetIOContext() { return ctx_; }

        void BlockingRun(uint16_t port, unsigned int threads = thread::hardware_concurrency());
        void AsyncRun(uint16_t port, unsigned int threads = thread::hardware_concurrency());

        void Terminate();

        void OnAcceptSocket(AcceptCallback &&cb) { accept_cb_ = std::move(cb); }

        template<class T, class Fn, class ... Args>
        requires std::derived_from<T, ServerChannelAdapter<typename T::Type>> && std::invocable<Fn, T&>
        void AcceptChannel(Fn &&func, Args &&...args);

        void HandleErrorCode(ErrorCodeCallback &&cb) { error_code_cb_ = std::move(cb); }
        void CatchException(ExceptionCallback &&cb) { exception_cb_ = std::move(cb); }

    private:
        awaitable<void> WaitForChannel(uint16_t port);

    private:
        IOContext ctx_;
        IOContextWorkGuard guard_;
#ifdef URANUS_SSL
        SSLContext ssl_ctx_;
#endif
        TcpAcceptor acceptor_;

        vector<jthread> pool_;

        AcceptCallback accept_cb_;
        ErrorCodeCallback error_code_cb_;
        ExceptionCallback exception_cb_;
    };

    template<class T, class Fn, class ... Args>
    requires std::derived_from<T, ServerChannelAdapter<typename T::Type>> && std::invocable<Fn, T &>
    void ServerBootstrap::AcceptChannel(Fn &&func, Args &&...args) {
        this->OnAcceptSocket([func = std::forward<Fn>(func), ...args = std::forward<Args>(args)](TcpSocket &&socket) mutable  {
            auto ch = std::make_shared<T>(std::move(socket), std::forward<Args>(args)...);
            std::invoke(func, *ch);
            return ch;
        });
    }
}
