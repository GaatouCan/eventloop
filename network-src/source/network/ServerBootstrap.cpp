#include "network/ServerBootstrap.h"
#include "network/MultiIOContextPool.h"

namespace uranus::network {
    ServerBootstrap::ServerBootstrap()
        : guard_(asio::make_work_guard(ctx_)),
          acceptor_(ctx_) {
    }

    ServerBootstrap::~ServerBootstrap() {
    }

    void ServerBootstrap::RunInBlock(uint16_t port, unsigned int threads) {
    }

    void ServerBootstrap::Run(uint16_t port, unsigned int threads) {
    }

    void ServerBootstrap::Terminate() {
    }

    void ServerBootstrap::OnAcceptSocket(const AcceptCallback &func) {
    }

    awaitable<void> ServerBootstrap::WaitForChannel(uint16_t port) {
    }
}
