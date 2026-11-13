#include <eventloop/DefaultEventLoop.h>
#include <gtest/gtest.h>

#include <csignal>
#include <iostream>
#include <absl/functional/any_invocable.h>

namespace {
    using uranus::eventloop::DefaultEventLoop;
    using uranus::eventloop::DefaultExecutor;
    using uranus::eventloop::ExecutorID;
    using absl::AnyInvocable;
    using Runnable = AnyInvocable<void()>;

    class RunnableEventLoop final : public DefaultEventLoop<Runnable> {

    public:
        RunnableEventLoop() {}
        ~RunnableEventLoop() override {}
    };

    class RunnableExecutor final : public DefaultExecutor<Runnable> {

    public:
        RunnableExecutor(RunnableEventLoop *loop, const ExecutorID &id)
            : DefaultExecutor(loop, id) {
            DefaultExecutor::onTimeout([](int64_t, uint32_t tick) {
                return [] {
                    std::cout << "onTimeout" << std::endl;
                };
            });
        }

        ~RunnableExecutor() override {}

    protected:
        void handleExecutable(Runnable &&elem) noexcept override {
            std::invoke(elem);
        }

        void disposeExecutable(Runnable &&elem) noexcept override {

        }
    };

    TEST(DefaultEventLoopTest, FindsExecutorAfterRegistration) {
        RunnableEventLoop loop;
        const auto executor = loop.buildExecutor<RunnableEventLoop, RunnableExecutor>();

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
            RunnableEventLoop loop;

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
