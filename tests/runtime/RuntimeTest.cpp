#include <actor/GameWorld.h>
#include <gtest/gtest.h>
#include <runtime/ApplicationLauncher.h>
#include <runtime/gateway/Gateway.h>
#include <runtime/player/AbstractPlayer.h>
#include <runtime/player/PlayerManager.h>
#include <runtime/service/AbstractService.h>
#include <runtime/service/ServiceManager.h>

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#ifdef _WIN32
#include <mimalloc-new-delete.h>
#endif

namespace {

    using uranus::actor::Package;
    using uranus::actor::PackageUnique;
    using uranus::actor::ActorContext;
    using uranus::actor::GameWorld;
    using uranus::runtime::AbstractPlayer;
    using uranus::runtime::AbstractService;
    using uranus::runtime::PlayerManager;
    using uranus::runtime::ServiceManager;
    using uranus::runtime::Gateway;
    using uranus::runtime::ApplicationLauncher;

    class DemoPlayer final : public AbstractPlayer {

    public:
        explicit DemoPlayer(ActorContext *ctx)
            : AbstractPlayer(ctx) {
            enableTick_ = false;
        }

        ~DemoPlayer() override = default;

        void onStart() override {
            auto pkg = Package::getUnique();
            pkg->setID(1001);
            pkg->setPayload("Hello World!");

            sendToService({1, 1}, std::move(pkg));
        }

        void onPackage(int32_t flag, int64_t src, Package *pkg) override {

        }

        PackageUnique onRequest(int32_t flag, int64_t src, Package *pkg) override {
            // TODO
            return nullptr;
        }

        void onReconnect() override {

        }
    };

    class DemoService final : public AbstractService {

    public:
        explicit DemoService(ActorContext *ctx)
            : AbstractService(ctx) {
            enableTick_ = false;
        }
        ~DemoService() override = default;

        [[nodiscard]] std::string name() const override {
            return "demo";
        }

        void onPackage(int32_t flag, int64_t src, Package *pkg) override {
            EXPECT_EQ(pkg->getID(), 1001);
        }

        PackageUnique onRequest(int32_t flag, int64_t src, Package *pkg) override {
            // TODO
            return nullptr;
        }
    };

    TEST(RuntimeTest, DemoGameWorld) {
        using namespace std::chrono_literals;

        char programName[] = "runtime_tests";
        char *argv[] = {programName, nullptr};
        std::jthread shutdown;

        ApplicationLauncher::run(1, argv, [&shutdown](GameWorld *world) {
            world->registerModule<PlayerManager>();
            world->registerModule<ServiceManager>();
            world->registerModule<Gateway>();

            if (auto *mgr = GET_MODULE(world, PlayerManager)) {
                mgr->registerPlayerT<DemoPlayer>();
            }

            if (auto *mgr = GET_MODULE(world, ServiceManager)) {
                mgr->registerServiceT<DemoService>("core.demo");
            }

            shutdown = std::jthread([world](std::stop_token stop) {
                while (!stop.stop_requested() && !world->isRunning()) {
                    std::this_thread::sleep_for(1ms);
                }

                std::mutex mutex;
                std::unique_lock lock(mutex);
                std::condition_variable_any ready;
                ready.wait_for(lock, stop, 5s, [] { return false; });
                if (!stop.stop_requested()) {
                    world->shutdownGracefully();
                }
            });
        });
    }
}
