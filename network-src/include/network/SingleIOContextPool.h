#pragma once

#include "IOContextPool.h"

#include <vector>
#include <thread>
#include <memory>


namespace uranus::network {

    class NETWORK_API SingleIOContextPool final : public IOContextPool {

    public:
        SingleIOContextPool();
        ~SingleIOContextPool() override;

        void Start(size_t threadNum) override;
        void Stop() override;

        asio::io_context &GetIOContext() override;

    private:
        std::unique_ptr<asio::io_context> ctx_;
        std::unique_ptr<asio::executor_work_guard<asio::io_context::executor_type>> guard_;

        std::vector<std::thread> pool_;
    };
}
