#pragma once

#include "IOContextPool.h"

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

        void Start(size_t threadNum) override;
        void Stop() override;

        IOContext &GetIOContext() override;

    private:
        struct alignas(std::hardware_destructive_interference_size) PoolNode {
            thread th;

            IOContext ctx{1};
            IOContextWorkGuard guard;

            PoolNode();
        };

        vector<PoolNode> pool_;
        atomic<size_t> next_;
    };
}
