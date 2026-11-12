#include <eventloop/DefaultEventLoop.h>
#include <gtest/gtest.h>

#include <csignal>
#include <iostream>

namespace {
    using uranus::eventloop::DefaultEventLoop;
    using uranus::eventloop::DefaultExecutor;
    using uranus::eventloop::ExecutorID;

    class TestExecutor final : public DefaultExecutor<int> {
    public:
        TestExecutor(EventLoopType *loop, const ExecutorID &id)
            : DefaultExecutor(loop, id) {
            DefaultExecutor::onTimeout([](int64_t, uint32_t) { return 0; });
        }

    protected:
        void handleExecutable(int &&) noexcept override {}
        void disposeExecutable(int &&) noexcept override {}
    };

    TEST(DefaultEventLoopTest, FindsExecutorAfterRegistration) {
        using Loop = DefaultEventLoop<int>;
        Loop loop;
        const auto executor = loop.buildExecutor<Loop, TestExecutor>();

        EXPECT_EQ(loop.findExecutor(executor->id()), nullptr);
        EXPECT_EQ(loop.find(executor->id()), nullptr);

        executor->start();

        EXPECT_EQ(loop.findExecutor(executor->id()).get(), executor.get());
        EXPECT_EQ(loop.find(executor->id()).get(), executor.get());
    }

    // 需要在终端手动按 Ctrl+C，默认跳过，避免自动测试等待人工输入。
    TEST(DefaultEventLoopTest, DISABLED_ShutsDownOnCtrlC) {
        bool received = false;

        {
            DefaultEventLoop<int> loop;

            loop.onSignal({SIGINT}, [&] {
                received = true;
                std::cout << "收到 Ctrl+C，开始停机" << std::endl;
                loop.shutdownGracefully();
            });

            std::cout << "启动事件循环，请稍后按 Ctrl+C" << std::endl;
            loop.run(2);

            EXPECT_TRUE(received);
            EXPECT_FALSE(loop.isRunning());
        }

        // 析构完成后，工作线程和计时线程均已退出。
        std::cout << "事件循环已析构，所有线程已退出" << std::endl;
    }
}
