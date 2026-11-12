#include <eventloop/DefaultEventLoop.h>
#include <gtest/gtest.h>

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
}
