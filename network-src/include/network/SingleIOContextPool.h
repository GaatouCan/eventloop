#pragma once

#include "IOContextPool.h"

#include <vector>
#include <thread>


namespace uranus::network {

    using std::vector;
    using std::thread;

    class NETWORK_API SingleIOContextPool final : public IOContextPool {

    public:
        SingleIOContextPool();
        ~SingleIOContextPool() override;

        void Start(size_t threadNum) override;
        void Stop() override;

        IOContext &GetIOContext() override;

    private:
        IOContext ctx_;
        IOContextWorkGuard guard_;

        vector<thread> pool_;
    };
}
