#include "network/SingleIOContextPool.h"

namespace uranus::network {
    SingleIOContextPool::SingleIOContextPool() = default;

    SingleIOContextPool::~SingleIOContextPool() {
        Stop();

        for (auto &th: pool_) {
            if (th.joinable()) {
                th.join();
            }
        }
    }

    void SingleIOContextPool::Start(const size_t threadNum) {
        ctx_ = std::make_unique<asio::io_context>(static_cast<int>(threadNum));
        guard_ = std::make_unique<asio::executor_work_guard<asio::io_context::executor_type>>(asio::make_work_guard(*ctx_));

        pool_ = std::vector<std::thread>(threadNum);
        for (auto &val: pool_) {
            val = std::thread([this]() {
                ctx_->run();
            });
        }
    }

    void SingleIOContextPool::Stop() {
        if (ctx_->stopped())
            return;

        guard_->reset();
        ctx_->stop();
    }

    asio::io_context &SingleIOContextPool::GetIOContext() {
        return *ctx_;
    }
}
