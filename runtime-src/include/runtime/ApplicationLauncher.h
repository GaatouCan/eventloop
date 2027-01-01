#pragma once

#include "runtime/runtime.export.h"

#include <memory>
#include <absl/flags/declare.h>
#include <absl/functional/any_invocable.h>
#include <common/noncopy.h>

namespace uranus::actor {
    class GameWorld;
}

RUNTIME_API ABSL_DECLARE_FLAG(std::string, config);

namespace uranus::runtime {

    using actor::GameWorld;
    using absl::AnyInvocable;
    using std::unique_ptr;
    using std::make_unique;


    class RUNTIME_API ApplicationLauncher final {

        ApplicationLauncher();
        ~ApplicationLauncher();

    public:
        DISABLE_COPY_MOVE(ApplicationLauncher)

        static ApplicationLauncher *instance();

        static void run(int argc, char **argv, AnyInvocable<void(GameWorld *)> &&cb);

    private:
        void _run(int argc, char **argv, AnyInvocable<void(GameWorld *)> &&cb);

    private:
        unique_ptr<GameWorld> world_;
    };
}
