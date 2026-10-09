#include "actor/DefaultGameWorld.h"

#include <spdlog/sinks/stdout_color_sinks.h>

namespace uranus::actor {

    static constexpr auto kDefaultGameWorldLogger = "GameWorld";

    DefaultGameWorld::DefaultGameWorld() {
        if (spdlog::get(kDefaultGameWorldLogger) == nullptr) {
            const auto logger = spdlog::stdout_color_mt(kDefaultGameWorldLogger);
            logger->set_level(spdlog::level::info);
        }
    }

    DefaultGameWorld::~DefaultGameWorld() {
    }

    shared_ptr<spdlog::logger> DefaultGameWorld::GetLogger() const noexcept {
        return spdlog::get(kDefaultGameWorldLogger);
    }

    void DefaultGameWorld::Run(const int num) {
        DefaultEventLoop::Run(num);
    }

    void DefaultGameWorld::Start(const int num) {
        DefaultEventLoop::Start(num);
    }

    void DefaultGameWorld::ShutdownGracefully() {
        DefaultEventLoop::ShutdownGracefully();
    }
}
