#include "network/SingleIOContextPool.h"

namespace uranus::network {
    SingleIOContextPool::SingleIOContextPool()
        : guard_(asio::make_work_guard(ctx_)) {

    }

    SingleIOContextPool::~SingleIOContextPool() {
        Stop();

        for (auto &th: pool_) {
            if (th.joinable()) {
                th.join();
            }
        }
    }

    void SingleIOContextPool::Start(const size_t threadNum) {
        if (threadNum == 0)
            throw std::invalid_argument("Thread num cannot be zero");

        pool_ = vector<thread>(threadNum);
        for (auto &val: pool_) {
            val = thread([this]() {
                ctx_.run();
            });
        }
    }

    void SingleIOContextPool::Stop() {
        if (ctx_.stopped())
            return;

        guard_.reset();
        ctx_.stop();
    }

    IOContext &SingleIOContextPool::GetIOContext() {
        return ctx_;
    }
}
