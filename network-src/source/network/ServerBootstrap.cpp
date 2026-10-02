#include "network/ServerBootstrap.h"

// #include <asio/signal_set.hpp>

namespace uranus::network {
    ServerBootstrap::ServerBootstrap()
        : guard_(asio::make_work_guard(ctx_)),
#ifdef URANUS_SSL
          ssl_ctx_(asio::ssl::context::tlsv13_server),
#endif
          acceptor_(ctx_) {
    }

    ServerBootstrap::~ServerBootstrap() {
        this->ShutdownGracefully();

        for (auto &val: pool_) {
            if (val.joinable()) {
                val.join();
            }
        }
    }

#ifdef URANUS_SSL
    void ServerBootstrap::UseCertificateChainFile(const string &filename) {
        ssl_ctx_.use_certificate_chain_file(filename);
    }

    void ServerBootstrap::UsePrivateKeyFile(const string &filename) {
        ssl_ctx_.use_private_key_file(filename, asio::ssl::context::pem);
    }
#endif

    void ServerBootstrap::Run(const uint16_t port, const unsigned int threads) {
        if (threads <= 0)
            throw std::invalid_argument("Thread num must be greater than zero");

#ifdef URANUS_SSL
        ssl_ctx_.set_options(
            asio::ssl::context::no_sslv2 |
            asio::ssl::context::no_sslv3 |
            asio::ssl::context::default_workarounds |
            asio::ssl::context::single_dh_use
        );
#endif
        if (pool_.empty()) {
            for (auto i = 0; i < threads; i++) {
                pool_.emplace_back([this] {
                    ctx_.run();
                });
            }
        }

        co_spawn(ctx_, WaitForChannel(port), detached);

        // asio::signal_set signals(ctx_, SIGINT, SIGTERM);
        // signals.async_wait([this](auto, auto) {
        //     this->Terminate();
        // });

        ctx_.run();
    }

    void ServerBootstrap::Start(const uint16_t port, const unsigned int threads) {
#ifdef URANUS_SSL
        ssl_ctx_.set_options(
            asio::ssl::context::no_sslv2 |
            asio::ssl::context::no_sslv3 |
            asio::ssl::context::default_workarounds |
            asio::ssl::context::single_dh_use
        );
#endif

        if (pool_.empty()) {
            for (auto i = 0; i < threads; i++) {
                pool_.emplace_back([this](const std::stop_token &token) {
                    ctx_.run();
                });
            }
        }

        co_spawn(ctx_, WaitForChannel(port), detached);
    }

    void ServerBootstrap::ShutdownGracefully() {
        if (ctx_.stopped())
            return;

        acceptor_.close();
        guard_.reset();
        ctx_.stop();

        for (auto &th : pool_) {
            th.request_stop();
        }
    }

    awaitable<void> ServerBootstrap::WaitForChannel(uint16_t port) {
        try {
            acceptor_.open(asio::ip::tcp::v4());
            acceptor_.bind({asio::ip::tcp::v4(), port});
            acceptor_.listen();

            while (!ctx_.stopped()) {
                asio::ip::tcp::socket socket(asio::make_strand(ctx_));
                auto [ec] = co_await acceptor_.async_accept(socket);

                if (ec && ec != asio::error::operation_aborted) {
                    if (error_code_cb_) {
                        std::invoke(error_code_cb_, ec);
                    }
                    continue;
                }

                if (!socket.is_open()) {
                    continue;
                }

#ifdef URANUS_SSL
                const auto ch = std::invoke(accept_cb_, TcpSocket(std::move(socket), ssl_ctx_));
#else
                const auto ch = std::invoke(accept_cb_, std::move(socket));
#endif

                if (!ch)
                    continue;

                ch->Connect();
            }
        } catch (std::exception &e) {
            if (exception_cb_) {
                std::invoke(exception_cb_, e);
            }
        }
    }
}
