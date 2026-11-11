#include "network/ServerBootstrap.h"

#include <asio/strand.hpp>

namespace uranus::network {
    ServerBootstrap::ServerBootstrap()
        : guard_(asio::make_work_guard(ctx_)),
#ifdef URANUS_SSL
          sslContext_(asio::ssl::context::tlsv13_server),
#endif
          acceptor_(ctx_) {
    }

    ServerBootstrap::~ServerBootstrap() {
        this->shutdownGracefully();

        for (auto &val: pool_) {
            if (val.joinable()) {
                val.join();
            }
        }
    }

#ifdef URANUS_SSL
    void ServerBootstrap::useCertificateChainFile(const string &filename) {
        sslContext_.use_certificate_chain_file(filename);
    }

    void ServerBootstrap::usePrivateKeyFile(const string &filename) {
        sslContext_.use_private_key_file(filename, asio::ssl::context::pem);
    }
#endif

    void ServerBootstrap::run(const uint16_t port, const unsigned int threads) {
        if (threads <= 0)
            throw std::invalid_argument("Thread num must be greater than zero");

#ifdef URANUS_SSL
        sslContext_.set_options(
            asio::ssl::context::no_sslv2 |
            asio::ssl::context::no_sslv3 |
            asio::ssl::context::default_workarounds |
            asio::ssl::context::single_dh_use
        );
#endif
        if (pool_.empty()) {
            for (auto i = 1; i < threads; i++) {
                pool_.emplace_back([this] {
                    ctx_.run();
                });
            }
        }

        co_spawn(ctx_, waitForChannel(port), detached);

        // asio::signal_set signals(ctx_, SIGINT, SIGTERM);
        // signals.async_wait([this](auto, auto) {
        //     this->Terminate();
        // });

        ctx_.run();
    }

    void ServerBootstrap::start(const uint16_t port, const unsigned int threads) {
#ifdef URANUS_SSL
        sslContext_.set_options(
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

        co_spawn(ctx_, waitForChannel(port), detached);
    }

    void ServerBootstrap::shutdownGracefully() {
        if (ctx_.stopped())
            return;

        acceptor_.close();
        guard_.reset();
        ctx_.stop();

        for (auto &th : pool_) {
            th.request_stop();
        }
    }

    awaitable<void> ServerBootstrap::waitForChannel(uint16_t port) {
        try {
            acceptor_.open(asio::ip::tcp::v4());
            acceptor_.bind({asio::ip::tcp::v4(), port});
            acceptor_.listen();

            while (!ctx_.stopped()) {
                asio::ip::tcp::socket socket(asio::make_strand(ctx_));
                auto [ec] = co_await acceptor_.async_accept(socket);

                if (ec && ec != asio::error::operation_aborted) {
                    if (errorCodeCallback_) {
                        std::invoke(errorCodeCallback_, ec);
                    }
                    continue;
                }

                if (!socket.is_open()) {
                    continue;
                }

#ifdef URANUS_SSL
                const auto ch = std::invoke(acceptCallback_, TcpSocket(std::move(socket), sslContext_));
#else
                const auto ch = std::invoke(acceptCallback_, std::move(socket));
#endif

                if (!ch)
                    continue;

                ch->connect();
            }
        } catch (std::exception &e) {
            if (exceptionCallback_) {
                std::invoke(exceptionCallback_, e);
            }
        }
    }
}
