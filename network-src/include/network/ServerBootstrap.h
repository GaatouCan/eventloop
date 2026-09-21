#pragma once

#include "network.export.h"
#include "common.h"

#include <common/noncopy.h>
#include <memory>
#include <thread>
#include <functional>


namespace uranus::network {

    using std::unique_ptr;
    using std::shared_ptr;
    using std::make_unique;
    using std::make_shared;
    using std::function;
    using std::string;
    using asio::awaitable;

    class BaseChannel;
    class IOContextPool;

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

        // template<class T, class Fn, class ... Args>
        // requires std::derived_from<T, ServerChannelAdapter<typename T::Type>> && std::invocable<Fn, T&>
        // void AcceptChannel(Fn &&func, Args &&...args);

        void HandleErrorCode(const ErrorCodeCallback &cb) { error_code_cb_ = cb; }
        void CatchException(const ExceptionCallback &cb) { exception_cb_ = cb; }

    private:
        awaitable<void> WaitForChannel(uint16_t port);

    private:
        asio::io_context ctx_;
        asio::executor_work_guard<asio::io_context::executor_type> guard_;

#ifdef URANUS_SSL
        asio::ssl::context ssl_context_;
#endif

        TcpAcceptor acceptor_;

        unique_ptr<IOContextPool> pool_;

        AcceptCallback accept_cb_;
        ErrorCodeCallback error_code_cb_;
        ExceptionCallback exception_cb_;
    };
}
