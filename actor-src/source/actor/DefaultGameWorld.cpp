#include "actor/DefaultGameWorld.h"

#include <spdlog/sinks/stdout_color_sinks.h>

namespace uranus::actor {
    DefaultGameWorld::DefaultGameWorld() {
        logger_ = spdlog::stdout_color_st("GameWorld");
        logger_->set_level(spdlog::level::info);
    }

    DefaultGameWorld::~DefaultGameWorld() {
    }

    shared_ptr<spdlog::logger> DefaultGameWorld::GetLogger() const noexcept {
        return logger_;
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
