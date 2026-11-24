#include <gtest/gtest.h>
#include <runtime/ApplicationLauncher.h>
#include <runtime/gateway/Gateway.h>
#include <runtime/player/AbstractPlayer.h>
#include <runtime/player/PlayerManager.h>
#include <runtime/service/AbstractService.h>
#include <runtime/service/ServiceManager.h>

#include "actor/GameWorld.h"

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
        char programName[] = "runtime_tests";
        char *argv[] = {programName, nullptr};

        ApplicationLauncher::run(1, argv, [](GameWorld *world) {
            world->registerModule<PlayerManager>();
            world->registerModule<ServiceManager>();
            world->registerModule<Gateway>();

            if (auto *mgr = GET_MODULE(world, PlayerManager)) {
                mgr->registerPlayerT<DemoPlayer>();
            }
        });
    }
}
