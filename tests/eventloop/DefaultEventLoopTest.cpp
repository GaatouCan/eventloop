#include <eventloop/DefaultEventLoop.h>
#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <condition_variable>
#include <csignal>
#include <iostream>
#include <mutex>
#include <thread>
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
                    spdlog::info("on timeout");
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

    TEST(DefaultEventLoopTest, ExecutesRunnableLambdas) {
        const auto testThread = std::this_thread::get_id();
        const std::array<int, 3> expected{10, 20, 30};
        std::array<int, 3> results{};
        std::array<int, 3> executions{};
        std::array<std::thread::id, 3> workerThreads{};
        std::thread::id submitterThread;
        std::mutex mutex;
        std::condition_variable completed;
        int completedCount = 0;
        bool completedInTime = false;

        {
            RunnableEventLoop loop;
            const auto executor = loop.buildExecutor<RunnableEventLoop, RunnableExecutor>();
            executor->start();

            std::jthread submitter([&] {
                submitterThread = std::this_thread::get_id();
                // 启动后再提交；此时停机请求也会与 run 的启动锁串行。
                while (!loop.isRunning()) {
                    std::this_thread::yield();
                }

                for (std::size_t index = 0; index < expected.size(); ++index) {
                    executor->execute([&, index, value = expected[index]] {
                        {
                            std::lock_guard lock{mutex};
                            results[index] = value;
                            ++executions[index];
                            workerThreads[index] = std::this_thread::get_id();
                            ++completedCount;
                        }
                        completed.notify_one();
                    });
                }

                {
                    std::unique_lock lock{mutex};
                    completedInTime = completed.wait_for(lock, std::chrono::seconds{5}, [&] {
                        return completedCount >= 3;
                    });
                }

                // 等待超时也请求停机，释放 run 的信号等待。
                loop.shutdownGracefully();
            });

            loop.run(2);
            submitter.join();
        }

        // loop 析构已等待 worker 退出，下面可以直接读取最终结果。
        EXPECT_TRUE(completedInTime) << "Runnable tasks did not complete within 5 seconds";
        EXPECT_EQ(completedCount, 3);
        EXPECT_EQ(results, expected);
        for (std::size_t index = 0; index < expected.size(); ++index) {
            EXPECT_EQ(executions[index], 1) << "Task index: " << index;
            EXPECT_NE(workerThreads[index], std::thread::id{});
            EXPECT_NE(workerThreads[index], testThread);
            EXPECT_NE(workerThreads[index], submitterThread);
        }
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
