#pragma once

#include "IOContextPool.h"

#include <thread>
#include <vector>


namespace uranus::network {

    class NETWORK_API MultiIOContextPool final : public IOContextPool {

    public:
        MultiIOContextPool();
        ~MultiIOContextPool() override;

        void Start(size_t threadNum) override;
        void Stop() override;

        asio::io_context &GetIOContext() override;

    private:
        struct alignas(std::hardware_destructive_interference_size) PoolNode {
            std::thread th;
            asio::io_context ctx{1};
            asio::executor_work_guard<asio::io_context::executor_type> guard;

            PoolNode();
        };

        std::vector<PoolNode> pool_;
        std::atomic<size_t> next_;
    };
}
