#pragma once

#include "network/IOContextPool.h"

#include <thread>
#include <vector>


namespace uranus::network {

    using std::vector;
    using std::thread;
    using std::atomic;

    class NETWORK_API MultiIOContextPool final : public IOContextPool {

    public:
        MultiIOContextPool();
        ~MultiIOContextPool() override;

        void start(size_t threadNum) override;
        void stop() override;

        io_context &getIOContext() override;

    private:
        struct alignas(std::hardware_destructive_interference_size) PoolNode {
            thread th;

            io_context ctx{1};
            asio::executor_work_guard<io_context::executor_type> guard;

            PoolNode();
        };

        vector<PoolNode> pool_;
        atomic<size_t> next_;
    };
}
