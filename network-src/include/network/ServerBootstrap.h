#pragma once

#include "ServerChannelAdapter.h"

#include <thread>
#include <functional>
#include <asio/io_context.hpp>

namespace uranus::network {

    using std::unique_ptr;
    using std::shared_ptr;
    using std::make_unique;
    using std::make_shared;
    using std::vector;
    using std::thread;
    using std::function;
    using std::string;
    using asio::awaitable;

    class BaseChannel;

    class NETWORK_API ServerBootstrap final {

        using AcceptCallback = function<shared_ptr<BaseChannel>(TcpSocket &&)>;
        using ExceptionCallback = function<void(std::exception &e)>;
        using ErrorCodeCallback = function<void(std::error_code)>;

    public:
        ServerBootstrap();
        ~ServerBootstrap();

        DISABLE_COPY_MOVE(ServerBootstrap)

#ifdef URANUS_SSL
        void UseCertificateChainFile(const string &filename);
        void UsePrivateKeyFile(const string &filename);
#endif

        void RunInBlock(uint16_t port, unsigned int threads = std::thread::hardware_concurrency());

        /// The internal io_context not run in the called thread
        void Run(uint16_t port, unsigned int threads = std::thread::hardware_concurrency());

        void Terminate();

        void OnAcceptSocket(const AcceptCallback &func);

        template<class T, class Fn, class ... Args>
        requires std::derived_from<T, ServerChannelAdapter<typename T::Type>> && std::invocable<Fn, T&>
        void AcceptChannel(Fn &&func, Args &&...args);

        void HandleErrorCode(const ErrorCodeCallback &cb) { error_code_cb_ = cb; }
        void CatchException(const ExceptionCallback &cb) { exception_cb_ = cb; }

    private:
        awaitable<void> WaitForChannel(uint16_t port);

    private:
        unique_ptr<IOContext> ctx_;
        unique_ptr<IOContextWorkGuard> guard_;
#ifdef URANUS_SSL
        SSLContext ssl_ctx_;
#endif
        unique_ptr<TcpAcceptor> acceptor_;

        vector<thread> pool_;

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
