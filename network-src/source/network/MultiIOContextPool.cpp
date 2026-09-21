#include "network/MultiIOContextPool.h"

namespace uranus::network {
    MultiIOContextPool::MultiIOContextPool() = default;

    MultiIOContextPool::~MultiIOContextPool() {
        Stop();

        for (auto &[th, ctx, guard]: pool_) {
            if (th.joinable()) {
                th.join();
            }
        }
    }

    void MultiIOContextPool::Start(const size_t threadNum) {
        if (threadNum == 0)
            throw std::invalid_argument("Thread num cannot be zero");

        pool_ = std::vector<PoolNode>(threadNum);
        for (auto &[th, ctx, guard]: pool_) {
            th = std::thread([&ctx] {
                ctx.run();
            });
        }
    }

    void MultiIOContextPool::Stop() {
        for (auto &[th, ctx, guard]: pool_) {
            if (!ctx.stopped()) {
                guard.reset();
                ctx.stop();
            }
        }
    }

    asio::io_context &MultiIOContextPool::GetIOContext() {
        if (pool_.empty()) {
            throw std::runtime_error("MultiIOContextPool::getIOContext(): pool is empty");
        }

        const size_t idx = next_.fetch_add(1, std::memory_order_relaxed);
        return pool_[idx % pool_.size()].ctx;
    }

    MultiIOContextPool::PoolNode::PoolNode()
        : guard(asio::make_work_guard(ctx)) {
    }
}
