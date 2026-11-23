#include <actor/ActorCommonInboundHandler.h>
#include <actor/DefaultGameWorld.h>
#include <actor/player/PlayerShell.h>
#include <actor/service/ServiceShell.h>
#include <gtest/gtest.h>

#ifdef _WIN32
#include <mimalloc-new-delete.h>
#endif

#include <chrono>
#include <future>
#include <memory>
#include <thread>
#include <vector>

namespace {
    using namespace std::chrono_literals;
    using uranus::actor::ActorCommonInboundHandler;
    using uranus::actor::BaseActor;
    using uranus::actor::DefaultGameWorld;
    using uranus::actor::Envelope;
    using uranus::actor::GameWorld;
    using uranus::actor::Package;
    using uranus::actor::PackageUnique;
    using uranus::actor::Runnable;
    using uranus::actor::ServerModule;
    using uranus::actor::player::BasePlayer;
    using uranus::actor::player::PlayerShell;
    using uranus::actor::service::BaseService;
    using uranus::actor::service::ServiceShell;

    class TestWorld final : public DefaultGameWorld {
    public:
        void registerModule(std::unique_ptr<ServerModule> &&) override {}
        ServerModule *getModule(const std::string &) const override { return nullptr; }
    };

    class TestPlayer final : public BasePlayer {
    public:
        using BasePlayer::BasePlayer;

        void onReconnect() override {}
        void onPackage(int32_t, int64_t, Package *) override {}
        PackageUnique onRequest(int32_t, int64_t, Package *) override { return {}; }
    };

    class TestService final : public BaseService {
    public:
        using BaseService::BaseService;

        std::string name() const override { return "TestService"; }
        void onPackage(int32_t, int64_t, Package *) override {}
        PackageUnique onRequest(int32_t, int64_t, Package *) override { return {}; }
    };

    std::shared_ptr<ServiceShell> startService(TestWorld &world) {
        auto shell = world.buildExecutor<GameWorld, ServiceShell>();
        shell->pipeline()->pushBack(new ActorCommonInboundHandler());
        shell->initialService({1, 1}, {new TestService(shell.get()), std::default_delete<BaseActor>{}});
        shell->start();
        return shell;
    }

    void runUntilComplete(TestWorld &world, std::future<void> &completed, Runnable submit = {}) {
        bool completedInTime = false;
        std::jthread observer([&] {
            while (!world.isRunning()) {
                std::this_thread::yield();
            }
            if (submit) {
                submit();
            }
            completedInTime = completed.wait_for(5s) == std::future_status::ready;
            world.shutdownGracefully();
        });

        world.run(1);
        observer.join();
        EXPECT_TRUE(completedInTime) << "Actor work did not complete within 5 seconds";
    }

    TEST(ActorShellTest, RunsSubmittedRunnableInServiceShell) {
        std::promise<void> completion;
        auto completed = completion.get_future();
        int executions = 0;
        int result = 0;
        bool inOwningShell = false;

        {
            TestWorld world;
            const auto shell = startService(world);

            runUntilComplete(world, completed, [&] {
                shell->runInThread([&, owner = shell.get(), value = std::make_unique<int>(42)] {
                    result = *value;
                    inOwningShell = owner->inLoopThread();
                    if (++executions == 1) {
                        completion.set_value();
                    }
                });
            });
        }

        EXPECT_EQ(executions, 1);
        EXPECT_EQ(result, 42);
        EXPECT_TRUE(inOwningShell);
    }

    TEST(ActorShellTest, PreservesPlayerRunnableOrderAcrossRegistration) {
        std::promise<void> completion;
        auto completed = completion.get_future();
        std::vector<int> results;
        bool inOwningShell = true;

        {
            TestWorld world;
            const auto shell = world.buildExecutor<GameWorld, PlayerShell>();
            shell->pipeline()->pushBack(new ActorCommonInboundHandler());
            shell->initialPlayer({}, {1, 1}, {new TestPlayer(shell.get()), std::default_delete<BaseActor>{}});

            const auto record = [&, owner = shell.get()](int value) {
                inOwningShell &= owner->inLoopThread();
                results.push_back(value);
                if (results.size() == 2) {
                    completion.set_value();
                }
            };
            shell->runInThread([record] { record(1); });
            shell->start();
            shell->runInThread([record] { record(2); });
            EXPECT_TRUE(results.empty());

            runUntilComplete(world, completed);
        }

        EXPECT_EQ(results, (std::vector<int>{1, 2}));
        EXPECT_TRUE(inOwningShell);
    }

    TEST(ActorShellTest, DeliversActorTaskToOwningActor) {
        std::promise<void> completion;
        auto completed = completion.get_future();
        bool receivedExpectedActor = false;
        bool inOwningShell = false;
        int executions = 0;

        {
            TestWorld world;
            const auto shell = startService(world);
            shell->pushEnvelope(Envelope::fromTask(0, 0, [&, owner = shell.get()](BaseActor *actor) {
                receivedExpectedActor = actor == owner->getService();
                inOwningShell = owner->inLoopThread();
                if (++executions == 1) {
                    completion.set_value();
                }
            }));

            runUntilComplete(world, completed);
        }

        EXPECT_EQ(executions, 1);
        EXPECT_TRUE(receivedExpectedActor);
        EXPECT_TRUE(inOwningShell);
    }
}
