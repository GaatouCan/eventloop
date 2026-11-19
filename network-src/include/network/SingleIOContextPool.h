#pragma once

#include "network/IOContextPool.h"

#include <vector>
#include <thread>


namespace uranus::network {

    using std::vector;
    using std::thread;

    class NETWORK_API SingleIOContextPool final : public IOContextPool {

    public:
        SingleIOContextPool();
        ~SingleIOContextPool() override;

        void start(size_t threadNum) override;
        void stop() override;

        io_context &getIOContext() override;

    private:
        io_context ctx_;
        asio::executor_work_guard<io_context::executor_type> guard_;

        vector<thread> pool_;
    };
}
